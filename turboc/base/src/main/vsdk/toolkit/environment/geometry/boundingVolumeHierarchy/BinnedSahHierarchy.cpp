//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

// C++ port note: not inline (it is in the cpp port), as Turbo C++ 3.0
// rejects a loop in an inline constructor ("Expression syntax").
BinnedSahHierarchy::RaySlab::RaySlab(const Ray &ray)
{
    const Vector3Dd &o = ray.getOrigin();
    const Vector3Dd &d = ray.getDirection();
    origin[0] = o.x(); origin[1] = o.y(); origin[2] = o.z();
    // C++ port note: filled one by one, without an aggregate initializer of
    // non constant values
    double direction[3];
    direction[0] = d.x(); direction[1] = d.y(); direction[2] = d.z();
    // Only a component exactly zero is parallel: any other one, however
    // small, uses its reciprocal, so no hit is lost to the slab test.
    int a;
    for (a = 0; a < 3; a++) {
        parallel[a] = direction[a] == 0.0;
        inverse[a] = parallel[a] ? 0.0 : 1.0 / direction[a];
    }
}

/**
Axis aligned box of the build. The default box is the "negative box"
[+inf, -inf] of [WALD2007].3.4: enclosing it in another box leaves that box
unchanged, so bins and partitions grow without emptiness checks.
*/
class _BinnedSahBox {
  public:
    double minimum[3];
    double maximum[3];

    _BinnedSahBox()
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = 1e30;
            maximum[a] = -1e30;
        }
    }

    BOOLEAN isEmpty() const
    {
        return minimum[0] > maximum[0] || minimum[1] > maximum[1] || minimum[2] > maximum[2];
    }

    void enclose(const _BinnedSahBox &other)
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = other.minimum[a] < minimum[a] ? other.minimum[a] : minimum[a];
            maximum[a] = other.maximum[a] > maximum[a] ? other.maximum[a] : maximum[a];
        }
    }

    void enclosePoint(const double *point)
    {
        for (int a = 0; a < 3; a++) {
            minimum[a] = point[a] < minimum[a] ? point[a] : minimum[a];
            maximum[a] = point[a] > maximum[a] ? point[a] : maximum[a];
        }
    }

    double centroid(int axis) const
    {
        return 0.5 * (minimum[axis] + maximum[axis]);
    }

    double extent(int axis) const
    {
        return maximum[axis] - minimum[axis];
    }

    /** Half the surface area: the SAH cost of [WALD2007].3.1 drops the
    constant factors and only compares ratios */
    double halfArea() const
    {
        if (isEmpty()) {
            return 0.0;
        }
        const double dx = maximum[0] - minimum[0];
        const double dy = maximum[1] - minimum[1];
        const double dz = maximum[2] - minimum[2];
        return dx * dy + dy * dz + dz * dx;
    }
};

/** Pending node of the top-down build */
class _BinnedSahBuildTask {
  public:
    int node;
    int first;
    int count;
    int depth;
};

static void
setNodeBounds(ArrayList<double> &nodeBounds, int node, const _BinnedSahBox &box)
{
    for (int a = 0; a < 3; a++) {
        nodeBounds.get(6L * node + a) = box.minimum[a];
        nodeBounds.get(6L * node + 3 + a) = box.maximum[a];
    }
}

static void
setNodeLinks(ArrayList<int> &nodeLinks, int node, int leftOrFirst, int count)
{
    nodeLinks.get(2L * node) = leftOrFirst;
    nodeLinks.get(2L * node + 1) = count;
}

/** Appends a node with an empty box and no links; returns its index */
static int
addEmptyNode(ArrayList<double> &nodeBounds, ArrayList<int> &nodeLinks)
{
    const int node = (int)(nodeLinks.size() / 2);
    for (int k = 0; k < 6; k++) {
        nodeBounds.add(0.0);
    }
    nodeLinks.add(0);
    nodeLinks.add(0);
    setNodeBounds(nodeBounds, node, _BinnedSahBox());
    return node;
}

/** The built nodes, from the scratch to arrays of the allocator of the exact
size: the arrays are the stored hierarchy, not a buffer */
static void
freezeNodes(ArrayAllocator *allocator,
    const ArrayList<double> &scratchBounds, const ArrayList<int> &scratchLinks,
    ArrayList<double> &nodeBounds, ArrayList<int> &nodeLinks)
{
    allocator->allocateFloat64(nodeBounds, scratchBounds.size());
    for (long int i = 0; i < scratchBounds.size(); i++) {
        nodeBounds.get(i) = scratchBounds.get(i);
    }
    allocator->allocateInt32(nodeLinks, scratchLinks.size());
    for (long int k = 0; k < scratchLinks.size(); k++) {
        nodeLinks.get(k) = scratchLinks.get(k);
    }
}

static int
binOf(double centroid, double lo, double scale)
{
    // [WALD2007].3.3 Triangle-to-bin projection binID = k1 (c - k0); the
    // clamp replaces the (1 - epsilon) factor for centroids on the upper
    // bound of the centroid box.
    int bin = (int)((centroid - lo) * scale);
    if (bin < 0) {
        bin = 0;
    }
    if (bin > BinnedSahHierarchy::BIN_COUNT - 1) {
        bin = BinnedSahHierarchy::BIN_COUNT - 1;
    }
    return bin;
}

static BOOLEAN
findSplit(const ArrayList<_BinnedSahBox> &boxes,
    const ArrayList<int> &order, int first, int count,
    const _BinnedSahBox &centroidBox, int &outAxis, int &outBin, double &outCost)
{
    const int BINS = BinnedSahHierarchy::BIN_COUNT;
    BOOLEAN found = FALSE;
    for (int axis = 0; axis < 3; axis++) {
        const double extent = centroidBox.extent(axis);
        if (!(extent > 0.0)) {
            continue;
        }
        // [WALD2007].3.1 Bins of equal width over the centroid bounds; all
        // three axes are tried, [WALD2007] bins only the widest one.
        const double lo = centroidBox.minimum[axis];
        const double scale = (double)BINS / extent;

        // [WALD2007].3.4 Bin updates: count and full 3D bounds per bin,
        // starting from a negative box.
        _BinnedSahBox binBoxes[BinnedSahHierarchy::BIN_COUNT];
        int binCounts[BinnedSahHierarchy::BIN_COUNT];
        int b;
        for (b = 0; b < BINS; b++) {
            binCounts[b] = 0;
        }
        for (int i = first; i < first + count; i++) {
            const _BinnedSahBox &box = boxes.get(order.get(i));
            const int bin = binOf(box.centroid(axis), lo, scale);
            binCounts[bin]++;
            binBoxes[bin].enclose(box);
        }

        // [WALD2007].3.5 Plane evaluations: sweep from the right, then from
        // the left; the cost of a split after bin `b` is
        // countLeft * areaLeft + countRight * areaRight ([WALD2007].3.1).
        // Partitions with an empty side are rejected.
        double rightArea[BinnedSahHierarchy::BIN_COUNT];
        int rightCount[BinnedSahHierarchy::BIN_COUNT];
        _BinnedSahBox accumulated;
        int accumulatedCount = 0;
        for (b = BINS - 1; b > 0; b--) {
            accumulated.enclose(binBoxes[b]);
            accumulatedCount += binCounts[b];
            rightArea[b] = accumulated.halfArea();
            rightCount[b] = accumulatedCount;
        }
        accumulated = _BinnedSahBox();
        accumulatedCount = 0;
        for (b = 0; b < BINS - 1; b++) {
            accumulated.enclose(binBoxes[b]);
            accumulatedCount += binCounts[b];
            if (accumulatedCount == 0 || rightCount[b + 1] == 0) {
                continue;
            }
            const double cost = (double)accumulatedCount * accumulated.halfArea() +
                (double)rightCount[b + 1] * rightArea[b + 1];
            if (!found || cost < outCost) {
                found = TRUE;
                outCost = cost;
                outAxis = axis;
                outBin = b;
            }
        }
    }
    return found;
}

BinnedSahLeafVisitor::~BinnedSahLeafVisitor()
{
}

BinnedSahStoppingLeafVisitor::~BinnedSahStoppingLeafVisitor()
{
}

BinnedSahHierarchy::BinnedSahHierarchy() :
    arrayAllocator(HeapArrayAllocator::getInstance())
{
}

void
BinnedSahHierarchy::setArrayAllocator(ArrayAllocator *inArrayAllocator)
{
    arrayAllocator = inArrayAllocator;
}

ArrayAllocator *
BinnedSahHierarchy::getArrayAllocator() const
{
    return arrayAllocator;
}

int
BinnedSahHierarchy::getSizeInBytes() const
{
    return (int)nodeBounds.size() * Entity::DOUBLE_SIZE_IN_BYTES +
        (int)(nodeLinks.size() + primitiveOrder.size()) * Entity::INT_SIZE_IN_BYTES +
        Entity::INT_SIZE_IN_BYTES + 4 * Entity::POINTER_SIZE_IN_BYTES;
}

void
BinnedSahHierarchy::build(const ArrayList<double> &boxValues,
    int maximumLeafSize)
{
    if (maximumLeafSize < 1) {
        maximumLeafSize = 1;
    }
    const int primitiveCount = (int)(boxValues.size() / 6);
    int i;

    // [WALD2007].3.2 Initial setup: the box of every primitive, given by
    // the caller; the build only looks at these boxes.
    ArrayList<_BinnedSahBox> boxes(primitiveCount > 0 ? primitiveCount : 1);
    for (i = 0; i < primitiveCount; i++) {
        _BinnedSahBox box;
        for (int a = 0; a < 3; a++) {
            box.minimum[a] = boxValues.get(6 * i + a);
            box.maximum[a] = boxValues.get(6 * i + 3 + a);
        }
        boxes.add(box);
    }

    // [WALD2007].3.6 Nodes and primitive ids in two arrays, at most
    // 2N - 1 nodes, ids initialized to 0, 1, 2, ...
    arrayAllocator->allocateInt32(primitiveOrder, primitiveCount);
    for (i = 0; i < primitiveCount; i++) {
        primitiveOrder.get(i) = i;
    }

    // Built in heap scratch; `freezeNodes` moves the nodes to arrays of the
    // allocator, of the exact size.
    ArrayList<double> scratchBounds;
    ArrayList<int> scratchLinks;
    const long int maximumNodes = primitiveCount > 0 ? 2L * primitiveCount - 1 : 1;
    scratchBounds.ensureCapacity(6L * maximumNodes);
    scratchLinks.ensureCapacity(2L * maximumNodes);
    addEmptyNode(scratchBounds, scratchLinks);
    if (primitiveCount == 0) {
        // One empty leaf: its negative box never passes the slab test.
        freezeNodes(arrayAllocator, scratchBounds, scratchLinks, nodeBounds, nodeLinks);
        return;
    }

    ArrayList<_BinnedSahBuildTask> stack;
    _BinnedSahBuildTask task;
    task.node = 0;
    task.first = 0;
    task.count = primitiveCount;
    task.depth = 1;
    stack.add(task);

    ArrayList<int> scratch(primitiveCount);
    while (stack.size() > 0) {
        task = stack.get(stack.size() - 1);
        stack.remove(stack.size() - 1);

        // [WALD2007].3.2 Node bounds and centroid bounds of the range
        // (recomputed per node instead of tracked while partitioning).
        _BinnedSahBox bounds;
        _BinnedSahBox centroidBox;
        for (i = task.first; i < task.first + task.count; i++) {
            const _BinnedSahBox &box = boxes.get(primitiveOrder.get(i));
            bounds.enclose(box);
            double c[3];
            for (int a = 0; a < 3; a++) {
                c[a] = box.centroid(a);
            }
            centroidBox.enclosePoint(c);
        }
        setNodeBounds(scratchBounds, task.node, bounds);
        setNodeLinks(scratchLinks, task.node, task.first, task.count);

        // [WALD2007].3.8 Termination a): few primitives. The depth cap is
        // not in [WALD2007]: it bounds the traversal stack.
        if (task.count <= maximumLeafSize || task.depth >= MAXIMUM_DEPTH) {
            continue;
        }

        int axis = 0;
        int splitBin = 0;
        double splitCost = 0.0;
        int leftCount = 0;
        if (findSplit(boxes, primitiveOrder, task.first, task.count,
                centroidBox, axis, splitBin, splitCost)) {
            const double leafCost = (double)task.count * bounds.halfArea();
            // [WALD2007].3.8 Termination c): the split costs more than the
            // leaf (only for nodes small enough to stay a leaf).
            if (splitCost >= leafCost && task.count <= 2 * maximumLeafSize) {
                continue;
            }
            // [WALD2007].3.6 ID list partitioning with a temporary array;
            // stable: members of bins [0, splitBin] first.
            const double lo = centroidBox.minimum[axis];
            const double scale = (double)BIN_COUNT / centroidBox.extent(axis);
            scratch.clear();
            for (i = task.first; i < task.first + task.count; i++) {
                const int p = primitiveOrder.get(i);
                if (binOf(boxes.get(p).centroid(axis), lo, scale) <= splitBin) {
                    primitiveOrder.get(task.first + leftCount) = p;
                    leftCount++;
                }
                else {
                    scratch.add(p);
                }
            }
            for (long int k = 0; k < scratch.size(); k++) {
                primitiveOrder.get(task.first + leftCount + k) = scratch.get(k);
            }
        }
        else {
            // Every centroid is the same point: [WALD2007].3.8 b) would make
            // a leaf; the range is split in halves so the leaf size stays
            // bounded.
            leftCount = task.count / 2;
        }

        const int left = addEmptyNode(scratchBounds, scratchLinks);
        addEmptyNode(scratchBounds, scratchLinks);
        setNodeLinks(scratchLinks, task.node, left, 0);

        // Right first, so the left subtree is flattened first (depth first).
        _BinnedSahBuildTask rightTask;
        rightTask.node = left + 1;
        rightTask.first = task.first + leftCount;
        rightTask.count = task.count - leftCount;
        rightTask.depth = task.depth + 1;
        stack.add(rightTask);
        _BinnedSahBuildTask leftTask;
        leftTask.node = left;
        leftTask.first = task.first;
        leftTask.count = leftCount;
        leftTask.depth = task.depth + 1;
        stack.add(leftTask);
    }
    freezeNodes(arrayAllocator, scratchBounds, scratchLinks, nodeBounds, nodeLinks);
}

/**
The traversal loop shared by traverseClosest and traverse, on a non empty
hierarchy: a stack, nearest child first, nodes farther than the closest hit
skipped. Counts node visits and leaf entries locally; returns false on stack
overflow. The stacks are those of one level of the workspace.

C++ port note: the cpp port makes it a function template over two adapters
of the visitors; here it takes the closest hit visitor, which never stops,
or (when that one is null) the stopping visitor (no virtual call is added).
*/
static BOOLEAN
traverseNodes(
    const double *bounds,
    const int *links,
    const int *order,
    const Ray &ray,
    BinnedSahLeafVisitor *closestVisitor,
    BinnedSahStoppingLeafVisitor *stoppingVisitor,
    double &inOutBestT,
    long int &nodeVisits,
    long int &entryTests,
    int *nodeStack,
    double *distanceStack)
{
    const BinnedSahHierarchy::RaySlab slab(ray);
    const double rootDistance = slab.entry(bounds, 0, inOutBestT);
    if (rootDistance < 0.0) {
        return TRUE;
    }
    int sp = 0;
    nodeStack[sp] = 0;
    distanceStack[sp] = rootDistance;
    sp++;
    while (sp > 0) {
        sp--;
        if (distanceStack[sp] > inOutBestT) {
            continue;
        }
        const int node = nodeStack[sp];
        const int leftOrFirst = links[2L * node];
        const int count = links[2L * node + 1];
        nodeVisits++;
        if (count > 0) {
            for (int i = leftOrFirst; i < leftOrFirst + count; i++) {
                if (closestVisitor != NULL) {
                    closestVisitor->visit(order[i], inOutBestT);
                }
                else if (stoppingVisitor->visit(order[i], inOutBestT)) {
                    entryTests += i - leftOrFirst + 1;
                    return TRUE;
                }
            }
            entryTests += count;
            continue;
        }
        int left = leftOrFirst;
        int right = left + 1;
        double dl = slab.entry(bounds, left, inOutBestT);
        double dr = slab.entry(bounds, right, inOutBestT);
        // Push the farther child first, so the nearer one is visited first.
        if (dl >= 0.0 && dr >= 0.0 && dl < dr) {
            const int swapNode = left;
            left = right;
            right = swapNode;
            const double swapDistance = dl;
            dl = dr;
            dr = swapDistance;
        }
        if (sp + 2 > BinnedSahHierarchy::STACK_SIZE) {
            return FALSE;
        }
        if (dl >= 0.0) {
            nodeStack[sp] = left;
            distanceStack[sp] = dl;
            sp++;
        }
        if (dr >= 0.0) {
            nodeStack[sp] = right;
            distanceStack[sp] = dr;
            sp++;
        }
    }
    return TRUE;
}

BOOLEAN
BinnedSahHierarchy::traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
    double &inOutBestT) const
{
    return traverseClosest(ray, visitor, inOutBestT,
        (BinnedSahTraversalWorkspace *)NULL,
        BinnedSahTraversalWorkspace::INSTANCE_LEVEL);
}

BOOLEAN
BinnedSahHierarchy::traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
    double &inOutBestT, BinnedSahTraversalWorkspace *workspace, int level) const
{
    if (nodeLinks.size() == 0 || primitiveOrder.size() == 0) {
        return TRUE;
    }
    // In the heap, not on the stack (32 KB in the DOS programs)
    BinnedSahTraversalWorkspace *temporary =
        workspace != NULL ? (BinnedSahTraversalWorkspace *)NULL : new BinnedSahTraversalWorkspace();
    BinnedSahTraversalWorkspace *scratch = workspace != NULL ? workspace : temporary;
    // Counted locally, reported once: no shared write per node.
    long int nodeVisits = 0;
    long int entryTests = 0;
    const BOOLEAN completed = traverseNodes(ArrayListStorage<double>::data(nodeBounds), ArrayListStorage<int>::data(nodeLinks),
        ArrayListStorage<int>::data(primitiveOrder), ray,
        &visitor, (BinnedSahStoppingLeafVisitor *)NULL, inOutBestT, nodeVisits, entryTests,
        scratch->getNodeStack(level), scratch->getDistanceStack(level));
    RaytraceStatistics::recordInstanceLevelTraversal(scratch->getStatistics(),
        nodeVisits, entryTests);
    delete temporary;
    return completed;
}

BOOLEAN
BinnedSahHierarchy::traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
    double &inOutBestT, long int &nodeVisits, long int &entryTests) const
{
    return traverse(ray, visitor, inOutBestT, nodeVisits, entryTests,
        (BinnedSahTraversalWorkspace *)NULL,
        BinnedSahTraversalWorkspace::INSTANCE_LEVEL);
}

BOOLEAN
BinnedSahHierarchy::traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
    double &inOutBestT, long int &nodeVisits, long int &entryTests,
    BinnedSahTraversalWorkspace *workspace, int level) const
{
    if (nodeLinks.size() == 0 || primitiveOrder.size() == 0) {
        return TRUE;
    }
    // In the heap, not on the stack (32 KB in the DOS programs)
    BinnedSahTraversalWorkspace *temporary =
        workspace != NULL ? (BinnedSahTraversalWorkspace *)NULL : new BinnedSahTraversalWorkspace();
    BinnedSahTraversalWorkspace *scratch = workspace != NULL ? workspace : temporary;
    const BOOLEAN completed = traverseNodes(ArrayListStorage<double>::data(nodeBounds), ArrayListStorage<int>::data(nodeLinks),
        ArrayListStorage<int>::data(primitiveOrder), ray,
        (BinnedSahLeafVisitor *)NULL, &visitor, inOutBestT, nodeVisits, entryTests,
        scratch->getNodeStack(level), scratch->getDistanceStack(level));
    delete temporary;
    return completed;
}

const ArrayList<double> &
BinnedSahHierarchy::getNodeBounds() const
{
    return nodeBounds;
}

const ArrayList<int> &
BinnedSahHierarchy::getNodeLinks() const
{
    return nodeLinks;
}

const ArrayList<int> &
BinnedSahHierarchy::getPrimitiveOrder() const
{
    return primitiveOrder;
}

int
BinnedSahHierarchy::getLeftOrFirst(int node) const
{
    return nodeLinks.get(2L * node);
}

int
BinnedSahHierarchy::getCount(int node) const
{
    return nodeLinks.get(2L * node + 1);
}

long int
BinnedSahHierarchy::getNodeCount() const
{
    return nodeLinks.size() / 2;
}

int
BinnedSahHierarchy::getDepth() const
{
    if (nodeLinks.size() == 0) {
        return 0;
    }
    ArrayList<int> pendingNodes;
    ArrayList<int> pendingDepths;
    pendingNodes.add(0);
    pendingDepths.add(1);
    int maximum = 0;
    while (pendingNodes.size() > 0) {
        const long int last = pendingNodes.size() - 1;
        const int node = pendingNodes.get(last);
        const int d = pendingDepths.get(last);
        pendingNodes.remove(last);
        pendingDepths.remove(last);
        if (d > maximum) {
            maximum = d;
        }
        // Only the root of an empty hierarchy is a leaf without primitives.
        if (getCount(node) == 0 && getNodeCount() > 1) {
            pendingNodes.add(getLeftOrFirst(node));
            pendingDepths.add(d + 1);
            pendingNodes.add(getLeftOrFirst(node) + 1);
            pendingDepths.add(d + 1);
        }
    }
    return maximum;
}
