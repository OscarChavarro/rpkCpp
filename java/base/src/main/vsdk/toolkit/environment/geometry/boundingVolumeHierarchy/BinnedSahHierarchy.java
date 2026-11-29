//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.common.Entity;
import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.statistics.RaytraceStatistics;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Binary bounding volume hierarchy over axis aligned primitive boxes, built
top-down with the binned surface area heuristic of [WALD2007].3. It is the
single builder of vitral for binary hierarchies: it serves the triangles of
a mesh (`BinnedSahTriangleHierarchy`, bottom level), the meshes of a
`TriangleMeshGroup` and the transformed instances of a
`BinnedSahInstanceHierarchy` (top level), and the Vulkan 1.4 raytracer
uploads its result to the GPU for the compute path without
`VK_KHR_acceleration_structure`. The output follows the flat binary tree
contract of `doc/flatBinaryTreeContract.md`, and is stored in its flat
form: primitive arrays of node bounds, node links and primitive ids. Its traversal is the one of
`casTraverseBlas` in `computeAccelerationStructure.glsl`: a stack, nearest
child first, nodes farther than the closest hit skipped.

Build, following [WALD2007].3: primitives are binned by the centroid of
their box into `BIN_COUNT` bins that uniformly subdivide the centroid bounds
([WALD2007].3.1, .3.3); each bin keeps its count and the full 3D box of its
members, grown from a negative box ([WALD2007].3.4); the cost
`A_L N_L + A_R N_R` of the `BIN_COUNT - 1` partitions is evaluated with one
sweep from each side ([WALD2007].3.1, .3.5); the build rearranges one
primitive id array, with a temporary array ([WALD2007].3.6).

Deviations from [WALD2007]:
- the three axes are binned, not only the widest one (the alternative
  mentioned in [WALD2007].3.1);
- 12 bins (16 recommended, 4 already reasonable, [WALD2007].3.7);
- bin index clamped to `[0, BIN_COUNT - 1]` instead of the `K(1 - epsilon)`
  factor of [WALD2007].3.3;
- termination ([WALD2007].3.8): a node with all its centroids at one point
  is split in halves instead of becoming a leaf, a split more expensive
  than the leaf is still taken while the node holds more than twice
  `maximumLeafSize` primitives, and the depth is capped by
  `MAXIMUM_DEPTH` (bounded traversal stack);
- single threaded and deterministic: the parallel build of [WALD2007].4 is
  not used, so it runs on every vitral platform.
*/
public class BinnedSahHierarchy {
    public static final int BIN_COUNT = 12;
    public static final int MAXIMUM_DEPTH = 30;
    /** Leaf size of `build` when none is given (bottom level) */
    public static final int DEFAULT_MAXIMUM_LEAF_SIZE = 4;
    /** Traversal stack; it never holds more than `MAXIMUM_DEPTH + 1`
    entries */
    public static final int STACK_SIZE = 64;

    // The flat binary tree of doc/flatBinaryTreeContract.md, as primitive
    // arrays: six bounds per node (lo x, y, z, hi x, y, z), two links per node
    // (leftOrFirst, count) and the primitive ids in leaf order.
    private double[] nodeBounds = new double[0];
    private int[] nodeLinks = new int[0];
    private int[] primitiveOrder = new int[0];
    private int nodeCount = 0;
    // Allocates the arrays above
    private ArrayAllocator arrayAllocator = HeapArrayAllocator.getInstance();

    public BinnedSahHierarchy()
    {
    }

    /** Deep copy, with the allocator of the original (cpp copies the
    hierarchy by value) */
    public BinnedSahHierarchy(BinnedSahHierarchy other)
    {
        arrayAllocator = other.arrayAllocator;
        nodeBounds = copyOf(other.nodeBounds, other.nodeBounds.length);
        nodeLinks = copyOf(other.nodeLinks, other.nodeLinks.length);
        primitiveOrder = copyOf(other.primitiveOrder, other.primitiveOrder.length);
        nodeCount = other.nodeCount;
    }

    /** The allocator of the arrays of the next `build` */
    public void setArrayAllocator(ArrayAllocator inArrayAllocator)
    {
        arrayAllocator = inArrayAllocator;
    }

    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocator;
    }

    /**
    Bytes of the hierarchy, for memory accounting (`Entity.getSizeInBytes`):
    its node and primitive arrays and its fixed fields
    @return size in bytes
    */
    public int getSizeInBytes()
    {
        return nodeBounds.length * Entity.DOUBLE_SIZE_IN_BYTES +
            (nodeLinks.length + primitiveOrder.length) * Entity.INT_SIZE_IN_BYTES +
            Entity.INT_SIZE_IN_BYTES + 4 * Entity.POINTER_SIZE_IN_BYTES;
    }

    /** The first `length` values of an array, in an array of the allocator */
    private double[] copyOf(double[] values, int length)
    {
        double[] copy = arrayAllocator.allocateFloat64(length);
        System.arraycopy(values, 0, copy, 0, length);
        return copy;
    }

    /** The first `length` values of an array, in an array of the allocator */
    private int[] copyOf(int[] values, int length)
    {
        int[] copy = arrayAllocator.allocateInt32(length);
        System.arraycopy(values, 0, copy, 0, length);
        return copy;
    }

    private void setNodeBounds(int node, _BinnedSahBox box)
    {
        for ( int a = 0; a < 3; a++ ) {
            nodeBounds[6 * node + a] = box.minimum[a];
            nodeBounds[6 * node + 3 + a] = box.maximum[a];
        }
    }

    private void setNodeLinks(int node, int leftOrFirst, int count)
    {
        nodeLinks[2 * node] = leftOrFirst;
        nodeLinks[2 * node + 1] = count;
    }

    private static int binOf(double centroid, double lo, double scale)
    {
        // [WALD2007].3.3 Triangle-to-bin projection binID = k1 (c - k0); the
        // clamp replaces the (1 - epsilon) factor for centroids on the upper
        // bound of the centroid box.
        int bin = (int)((centroid - lo) * scale);
        if ( bin < 0 ) {
            bin = 0;
        }
        if ( bin > BIN_COUNT - 1 ) {
            bin = BIN_COUNT - 1;
        }
        return bin;
    }

    /** `outAxis`, `outBin` and `outCost` are one-element output holders. */
    private static boolean findSplit(ArrayList<_BinnedSahBox> boxes,
        int[] order, int first, int count,
        _BinnedSahBox centroidBox, int[] outAxis, int[] outBin, double[] outCost)
    {
        final int BINS = BIN_COUNT;
        boolean found = false;
        for ( int axis = 0; axis < 3; axis++ ) {
            final double extent = centroidBox.extent(axis);
            if ( !(extent > 0.0) ) {
                continue;
            }
            // [WALD2007].3.1 Bins of equal width over the centroid bounds; all
            // three axes are tried, [WALD2007] bins only the widest one.
            final double lo = centroidBox.minimum[axis];
            final double scale = (double)BINS / extent;

            // [WALD2007].3.4 Bin updates: count and full 3D bounds per bin,
            // starting from a negative box.
            _BinnedSahBox[] binBoxes = new _BinnedSahBox[BIN_COUNT];
            int[] binCounts = new int[BIN_COUNT];
            for ( int b = 0; b < BINS; b++ ) {
                binBoxes[b] = new _BinnedSahBox();
                binCounts[b] = 0;
            }
            for ( int i = first; i < first + count; i++ ) {
                final _BinnedSahBox box = boxes.get(order[i]);
                final int b = binOf(box.centroid(axis), lo, scale);
                binCounts[b]++;
                binBoxes[b].enclose(box);
            }

            // [WALD2007].3.5 Plane evaluations: sweep from the right, then from
            // the left; the cost of a split after bin `b` is
            // countLeft * areaLeft + countRight * areaRight ([WALD2007].3.1).
            // Partitions with an empty side are rejected.
            double[] rightArea = new double[BIN_COUNT];
            int[] rightCount = new int[BIN_COUNT];
            _BinnedSahBox accumulated = new _BinnedSahBox();
            int accumulatedCount = 0;
            for ( int b = BINS - 1; b > 0; b-- ) {
                accumulated.enclose(binBoxes[b]);
                accumulatedCount += binCounts[b];
                rightArea[b] = accumulated.halfArea();
                rightCount[b] = accumulatedCount;
            }
            accumulated = new _BinnedSahBox();
            accumulatedCount = 0;
            for ( int b = 0; b < BINS - 1; b++ ) {
                accumulated.enclose(binBoxes[b]);
                accumulatedCount += binCounts[b];
                if ( accumulatedCount == 0 || rightCount[b + 1] == 0 ) {
                    continue;
                }
                final double cost = (double)accumulatedCount * accumulated.halfArea() +
                    (double)rightCount[b + 1] * rightArea[b + 1];
                if ( !found || cost < outCost[0] ) {
                    found = true;
                    outCost[0] = cost;
                    outAxis[0] = axis;
                    outBin[0] = b;
                }
            }
        }
        return found;
    }

    /** Appends a node with an empty box and no links; returns its index */
    private int addEmptyNode()
    {
        final int node = nodeCount;
        nodeCount++;
        setNodeBounds(node, new _BinnedSahBox());
        setNodeLinks(node, 0, 0);
        return node;
    }

    /**
    `build(boxValues, DEFAULT_MAXIMUM_LEAF_SIZE)` (cpp default argument)
    */
    public void build(ArrayList<Double> boxValues)
    {
        build(boxValues, DEFAULT_MAXIMUM_LEAF_SIZE);
    }

    /**
    @param boxValues six values per primitive: lo x, y, z, hi x, y, z.
    Callers pad the boxes so rounding never hides a hit. An empty box
    (lo > hi) is allowed: its primitive is never reached.
    @param maximumLeafSize leaves are split while they hold more primitives
    than this and a split is cheaper (SAH), or while they hold more than
    twice this; values below 1 count as 1. Top levels over instances use 1,
    as a hardware TLAS.
    */
    public void build(ArrayList<Double> boxValues, int maximumLeafSize)
    {
        if ( maximumLeafSize < 1 ) {
            maximumLeafSize = 1;
        }
        final int primitiveCount = boxValues.size() / 6;

        // [WALD2007].3.2 Initial setup: the box of every primitive, given by
        // the caller; the build only looks at these boxes.
        ArrayList<_BinnedSahBox> boxes = new ArrayList<>(primitiveCount > 0 ? primitiveCount : 1);
        for ( int i = 0; i < primitiveCount; i++ ) {
            _BinnedSahBox box = new _BinnedSahBox();
            for ( int a = 0; a < 3; a++ ) {
                box.minimum[a] = boxValues.get(6 * i + a);
                box.maximum[a] = boxValues.get(6 * i + 3 + a);
            }
            boxes.add(box);
        }

        // [WALD2007].3.6 Nodes and primitive ids in two arrays, at most
        // 2N - 1 nodes, ids initialized to 0, 1, 2, ...
        primitiveOrder = arrayAllocator.allocateInt32(primitiveCount);
        for ( int i = 0; i < primitiveCount; i++ ) {
            primitiveOrder[i] = i;
        }

        final int maximumNodes = primitiveCount > 0 ? 2 * primitiveCount - 1 : 1;
        // Built in heap scratch of 2N - 1 nodes; `freezeNodes` moves the
        // nodes to arrays of the allocator, of the exact size.
        nodeBounds = new double[6 * maximumNodes];
        nodeLinks = new int[2 * maximumNodes];
        nodeCount = 0;
        addEmptyNode();
        if ( primitiveCount == 0 ) {
            // One empty leaf: its negative box never passes the slab test.
            freezeNodes();
            return;
        }

        ArrayList<_BinnedSahBuildTask> stack = new ArrayList<>();
        _BinnedSahBuildTask task = new _BinnedSahBuildTask();
        task.node = 0;
        task.first = 0;
        task.count = primitiveCount;
        task.depth = 1;
        stack.add(task);

        ArrayList<Integer> scratch = new ArrayList<>(primitiveCount);
        int[] axisHolder = new int[1];
        int[] splitBinHolder = new int[1];
        double[] splitCostHolder = new double[1];
        while ( stack.size() > 0 ) {
            task = stack.remove(stack.size() - 1);

            // [WALD2007].3.2 Node bounds and centroid bounds of the range
            // (recomputed per node instead of tracked while partitioning).
            _BinnedSahBox bounds = new _BinnedSahBox();
            _BinnedSahBox centroidBox = new _BinnedSahBox();
            double[] c = new double[3];
            for ( int i = task.first; i < task.first + task.count; i++ ) {
                final _BinnedSahBox box = boxes.get(primitiveOrder[i]);
                bounds.enclose(box);
                for ( int a = 0; a < 3; a++ ) {
                    c[a] = box.centroid(a);
                }
                centroidBox.enclosePoint(c);
            }
            setNodeBounds(task.node, bounds);
            setNodeLinks(task.node, task.first, task.count);

            // [WALD2007].3.8 Termination a): few primitives. The depth cap is
            // not in [WALD2007]: it bounds the traversal stack.
            if ( task.count <= maximumLeafSize || task.depth >= MAXIMUM_DEPTH ) {
                continue;
            }

            axisHolder[0] = 0;
            splitBinHolder[0] = 0;
            splitCostHolder[0] = 0.0;
            int leftCount = 0;
            if ( findSplit(boxes, primitiveOrder, task.first, task.count,
                    centroidBox, axisHolder, splitBinHolder, splitCostHolder) ) {
                final int axis = axisHolder[0];
                final int splitBin = splitBinHolder[0];
                final double splitCost = splitCostHolder[0];
                final double leafCost = (double)task.count * bounds.halfArea();
                // [WALD2007].3.8 Termination c): the split costs more than the
                // leaf (only for nodes small enough to stay a leaf).
                if ( splitCost >= leafCost && task.count <= 2 * maximumLeafSize ) {
                    continue;
                }
                // [WALD2007].3.6 ID list partitioning with a temporary array;
                // stable: members of bins [0, splitBin] first.
                final double lo = centroidBox.minimum[axis];
                final double scale = (double)BIN_COUNT / centroidBox.extent(axis);
                scratch.clear();
                for ( int i = task.first; i < task.first + task.count; i++ ) {
                    final int p = primitiveOrder[i];
                    if ( binOf(boxes.get(p).centroid(axis), lo, scale) <= splitBin ) {
                        primitiveOrder[task.first + leftCount] = p;
                        leftCount++;
                    }
                    else {
                        scratch.add(p);
                    }
                }
                for ( int i = 0; i < scratch.size(); i++ ) {
                    primitiveOrder[task.first + leftCount + i] = scratch.get(i);
                }
            }
            else {
                // Every centroid is the same point: [WALD2007].3.8 b) would make
                // a leaf; the range is split in halves so the leaf size stays
                // bounded.
                leftCount = task.count / 2;
            }

            final int left = addEmptyNode();
            addEmptyNode();
            setNodeLinks(task.node, left, 0);

            // Right first, so the left subtree is flattened first (depth first).
            _BinnedSahBuildTask rightTask = new _BinnedSahBuildTask();
            rightTask.node = left + 1;
            rightTask.first = task.first + leftCount;
            rightTask.count = task.count - leftCount;
            rightTask.depth = task.depth + 1;
            stack.add(rightTask);
            _BinnedSahBuildTask leftTask = new _BinnedSahBuildTask();
            leftTask.node = left;
            leftTask.first = task.first;
            leftTask.count = leftCount;
            leftTask.depth = task.depth + 1;
            stack.add(leftTask);
        }
        freezeNodes();
    }

    /** The built nodes, from the scratch to arrays of the allocator of the
    exact size: the arrays are the stored hierarchy, not a buffer */
    private void freezeNodes()
    {
        nodeBounds = copyOf(nodeBounds, 6 * nodeCount);
        nodeLinks = copyOf(nodeLinks, 2 * nodeCount);
    }

    /**
    Closest hit traversal: calls the visitor for the primitives of every
    leaf the ray reaches before `inOutBestT[0]`, nearest nodes first. A node
    whose entry equals `inOutBestT[0]` is still visited, so a visitor
    resolving ties by primitive index gets the same answer as a linear
    loop. Returns false when the stack would overflow (not reachable with
    `MAXIMUM_DEPTH < STACK_SIZE`); the caller then uses its linear loop.
    Node visits and leaf entries are reported as instance level work
    (`recordInstanceLevelTraversal`) to the counters of the workspace, or to
    `RaytraceStatistics` when it has none.
    Uses a temporary workspace: for cold callers.
    @param inOutBestT one-element input/output holder
    */
    public boolean traverseClosest(Ray ray, BinnedSahLeafVisitor visitor,
        double[] inOutBestT)
    {
        return traverseClosest(ray, visitor, inOutBestT, null,
            BinnedSahTraversalWorkspace.INSTANCE_LEVEL);
    }

    /**
    `traverseClosest` with the stacks of one level of a caller-owned
    workspace (a temporary one when it is null).
    @param inOutBestT one-element input/output holder
    @param workspace scratch of the calling thread, or null
    @param level nesting level of the traversal in the query
    (`BinnedSahTraversalWorkspace.INSTANCE_LEVEL`, `MESH_LEVEL`...)
    */
    public boolean traverseClosest(Ray ray, BinnedSahLeafVisitor visitor,
        double[] inOutBestT, BinnedSahTraversalWorkspace workspace, int level)
    {
        if ( nodeCount == 0 || primitiveOrder.length == 0 ) {
            return true;
        }
        final BinnedSahTraversalWorkspace scratch =
            workspace != null ? workspace : new BinnedSahTraversalWorkspace();
        // Counted locally, reported once: no shared write per node.
        long[] nodeVisits = scratch.clearedNodeVisits(level);
        long[] entryTests = scratch.clearedEntryTests(level);
        final boolean completed = traverseNodes(nodeBounds, nodeLinks,
            primitiveOrder, ray,
            scratch.neverStoppingVisitor(level, visitor), inOutBestT,
            nodeVisits, entryTests, scratch, level);
        RaytraceStatistics.recordInstanceLevelTraversal(scratch.getStatistics(),
            nodeVisits[0], entryTests[0]);
        return completed;
    }

    /**
    The traversal of `traverseClosest` for callers that keep their own
    statistics and may stop early: the visitor ends the traversal by
    returning true, and node visits and leaf entries are added to the given
    counters instead of being reported to `RaytraceStatistics` (nothing
    static is written, so concurrent callers share the hierarchy freely).
    Node entry is clipped at parameter zero: a caller with a minimum
    parameter applies it in its visitor. Returns false when the stack would
    overflow, as `traverseClosest`. Uses a temporary workspace: for cold
    callers.
    @param inOutBestT one-element input/output holder
    @param nodeVisits one-element accumulator (cpp reference)
    @param entryTests one-element accumulator (cpp reference)
    */
    public boolean traverse(Ray ray, BinnedSahStoppingLeafVisitor visitor,
        double[] inOutBestT, long[] nodeVisits, long[] entryTests)
    {
        return traverse(ray, visitor, inOutBestT, nodeVisits, entryTests,
            null, BinnedSahTraversalWorkspace.INSTANCE_LEVEL);
    }

    /**
    `traverse` with the stacks of one level of a caller-owned workspace (a
    temporary one when it is null).
    @param inOutBestT one-element input/output holder
    @param nodeVisits one-element accumulator (cpp reference)
    @param entryTests one-element accumulator (cpp reference)
    @param workspace scratch of the calling thread, or null
    @param level nesting level of the traversal in the query
    */
    public boolean traverse(Ray ray, BinnedSahStoppingLeafVisitor visitor,
        double[] inOutBestT, long[] nodeVisits, long[] entryTests,
        BinnedSahTraversalWorkspace workspace, int level)
    {
        if ( nodeCount == 0 || primitiveOrder.length == 0 ) {
            return true;
        }
        final BinnedSahTraversalWorkspace scratch =
            workspace != null ? workspace : new BinnedSahTraversalWorkspace();
        return traverseNodes(nodeBounds, nodeLinks, primitiveOrder, ray, visitor,
            inOutBestT, nodeVisits, entryTests, scratch, level);
    }

    /**
    The traversal loop shared by traverseClosest and traverse, on a non empty
    hierarchy: a stack, nearest child first, nodes farther than the closest hit
    skipped. Counts node visits and leaf entries locally; returns false on stack
    overflow. The stacks and the slab are those of one level of the workspace.
    (cpp: a template over the visitor type in an anonymous namespace)
    */
    private static boolean traverseNodes(
        double[] bounds,
        int[] links,
        int[] order,
        Ray ray,
        BinnedSahStoppingLeafVisitor visitor,
        double[] inOutBestT,
        long[] nodeVisits,
        long[] entryTests,
        BinnedSahTraversalWorkspace workspace,
        int level)
    {
        final RaySlab slab = workspace.getRaySlab(level, ray);
        final double rootDistance = slab.entry(bounds, 0, inOutBestT[0]);
        if ( rootDistance < 0.0 ) {
            return true;
        }
        int[] nodeStack = workspace.getNodeStack(level);
        double[] distanceStack = workspace.getDistanceStack(level);
        int sp = 0;
        nodeStack[sp] = 0;
        distanceStack[sp] = rootDistance;
        sp++;
        while ( sp > 0 ) {
            sp--;
            if ( distanceStack[sp] > inOutBestT[0] ) {
                continue;
            }
            final int node = nodeStack[sp];
            final int leftOrFirst = links[2 * node];
            final int count = links[2 * node + 1];
            nodeVisits[0]++;
            if ( count > 0 ) {
                for ( int i = leftOrFirst; i < leftOrFirst + count; i++ ) {
                    if ( visitor.visit(order[i], inOutBestT) ) {
                        entryTests[0] += i - leftOrFirst + 1;
                        return true;
                    }
                }
                entryTests[0] += count;
                continue;
            }
            int left = leftOrFirst;
            int right = left + 1;
            double dl = slab.entry(bounds, left, inOutBestT[0]);
            double dr = slab.entry(bounds, right, inOutBestT[0]);
            // Push the farther child first, so the nearer one is visited first.
            if ( dl >= 0.0 && dr >= 0.0 && dl < dr ) {
                final int swapNode = left;
                left = right;
                right = swapNode;
                final double swapDistance = dl;
                dl = dr;
                dr = swapDistance;
            }
            if ( sp + 2 > STACK_SIZE ) {
                return false;
            }
            if ( dl >= 0.0 ) {
                nodeStack[sp] = left;
                distanceStack[sp] = dl;
                sp++;
            }
            if ( dr >= 0.0 ) {
                nodeStack[sp] = right;
                distanceStack[sp] = dr;
                sp++;
            }
        }
        return true;
    }

    /** Node boxes, six values per node: lo x, y, z, hi x, y, z (read only) */
    public double[] getNodeBounds()
    {
        return nodeBounds;
    }

    /** Node links, two values per node: leftOrFirst, count (read only) */
    public int[] getNodeLinks()
    {
        return nodeLinks;
    }

    /** Primitive ids in leaf order (read only) */
    public int[] getPrimitiveOrder()
    {
        return primitiveOrder;
    }

    /** First child (inner node) or first position in the primitive order
    (leaf) of a node */
    public int getLeftOrFirst(int node)
    {
        return nodeLinks[2 * node];
    }

    /** Number of primitives of a leaf, 0 for an inner node */
    public int getCount(int node)
    {
        return nodeLinks[2 * node + 1];
    }

    public long getNodeCount()
    {
        return nodeCount;
    }

    /** Depth of the hierarchy (a single leaf has depth 1) */
    public int getDepth()
    {
        if ( nodeCount == 0 ) {
            return 0;
        }
        ArrayList<Integer> pendingNodes = new ArrayList<>();
        ArrayList<Integer> pendingDepths = new ArrayList<>();
        pendingNodes.add(0);
        pendingDepths.add(1);
        int maximum = 0;
        while ( pendingNodes.size() > 0 ) {
            final int last = pendingNodes.size() - 1;
            final int node = pendingNodes.get(last);
            final int d = pendingDepths.get(last);
            pendingNodes.remove(last);
            pendingDepths.remove(last);
            if ( d > maximum ) {
                maximum = d;
            }
            // Only the root of an empty hierarchy is a leaf without primitives.
            if ( getCount(node) == 0 && nodeCount > 1 ) {
                pendingNodes.add(getLeftOrFirst(node));
                pendingDepths.add(d + 1);
                pendingNodes.add(getLeftOrFirst(node) + 1);
                pendingDepths.add(d + 1);
            }
        }
        return maximum;
    }

    /** Slab entry parameters of a ray, shared by the traversals */
    public static final class RaySlab {
        public final double[] origin = new double[3];
        public final double[] inverse = new double[3];
        public final boolean[] parallel = new boolean[3];

        /** A slab to be set to a ray (see `set`), reused by a workspace */
        public RaySlab()
        {
        }

        public RaySlab(Ray ray)
        {
            set(ray);
        }

        /** Takes the entry parameters of a ray */
        public void set(Ray ray)
        {
            final Vector3Dd o = ray.getOrigin();
            final Vector3Dd d = ray.getDirection();
            origin[0] = o.x(); origin[1] = o.y(); origin[2] = o.z();
            final double[] direction = {d.x(), d.y(), d.z()};
            // Only a component exactly zero is parallel: any other one, however
            // small, uses its reciprocal, so no hit is lost to the slab test.
            for ( int a = 0; a < 3; a++ ) {
                parallel[a] = direction[a] == 0.0;
                inverse[a] = parallel[a] ? 0.0 : 1.0 / direction[a];
            }
        }

        /** Entry parameter of the ray in the box of a node clipped to
        [0, tMax], or -1 on a miss or an empty box (`casSlab`)
        @param bounds node boxes, six values per node (`getNodeBounds`)
        @param node index of the node */
        public double entry(double[] bounds, int node, double tMax)
        {
            double tNear = 0.0;
            double tFar = tMax;
            final int base = 6 * node;
            for ( int a = 0; a < 3; a++ ) {
                final double minimum = bounds[base + a];
                final double maximum = bounds[base + 3 + a];
                // Empty box (the negative box of an empty instance or mesh): the
                // swap below would otherwise turn it into a box that is entered.
                if ( minimum > maximum ) {
                    return -1.0;
                }
                if ( parallel[a] ) {
                    if ( origin[a] < minimum || origin[a] > maximum ) {
                        return -1.0;
                    }
                    continue;
                }
                double t0 = (minimum - origin[a]) * inverse[a];
                double t1 = (maximum - origin[a]) * inverse[a];
                if ( t0 > t1 ) {
                    final double swap = t0;
                    t0 = t1;
                    t1 = swap;
                }
                tNear = t0 > tNear ? t0 : tNear;
                tFar = t1 < tFar ? t1 : tFar;
                if ( tNear > tFar ) {
                    return -1.0;
                }
            }
            return tNear;
        }
    }
}
