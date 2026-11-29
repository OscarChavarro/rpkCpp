//= References:                                                             =
//= [SNYD1987] Snyder, John M. and Barr, Alan H. "Ray Tracing Complex       =
//=     Models Containing Surface Tessellations". SIGGRAPH '87, Computer    =
//=     Graphics 21(4), 1987, pp. 119-128.                                  =
//=     PDF: doc/references/[SNYD1987]_*.pdf                                =

package vsdk.toolkit.environment.geometry.spatialIndex;

import vsdk.toolkit.common.Entity;
import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
`SpatialIndex` over a hierarchy of uniform grids ([SNYD1987]), built from a
`SpatialGroupTree` as RenderPark builds its voxel grid from the scene
geometry:
- a grid over a group has floor(count^(1/3) + 1) cells along each axis,
  count being the number of primitives below the group, and covers the box
  of the group enlarged by DELTA_BOUND_FACTOR of its size;
- a member group whose box fits in one cell becomes a single item of the
  grid: a sub grid over it when it holds MINIMUM_ITEMS_FOR_SUB_GRID
  primitives or more, otherwise the group itself, whose members are tested
  in order behind a test of its box;
- a member group that does not fit in a cell is replaced by its members,
  and a primitive member is an item of its own;
- every item is listed in each cell its box, enlarged as the grid box, overlaps.

A query walks the cells the ray crosses in order and tests the items of
each cell in list order, each item once per query (the workspace mailbox, of
`getWorkspaceSize()` entries, one per item). The traversal ends after the
first cell entered beyond the parameter of the accepted hit.

ANY_HIT follows RenderPark's grid too: a group item ends at its first
accepted hit, and the traversal goes on, with the interval shortened to the
accepted hit, until it leaves the cells before it; the blocker returned is
the one RenderPark's grid returns, not necessarily the first accepted one.

Traversal arithmetic is in double precision and prunes only; the test of the
caller decides every hit and receives the query's minimum parameter.

Correspondence with [SNYD1987]:
- section 3.1: a grid is a box divided in cells, each non-empty cell with
  the list of the objects inside it; section 3.2: lists and grids nest, a
  grid or list being an object of another one (here a sub grid or a group
  item);
- Figure 6 (generic object engrid): an item goes to every cell its box
  overlaps. The clipping of a primitive's box to each cell (Figure 7) is not
  done;
- Figures 9 and 10 (ray / 3D grid): the cell walk, with the parameters of
  the next boundary along each axis and their increments, stepping along the
  smallest; double precision, as the paper's implementation (section 5.2);
- Figure 11 (an object in several cells): the paper accepts a hit only if it
  lies inside the current cell; here the walk instead goes on until it
  enters a cell beyond the closest hit, which gives the same closest hit;
- not in the paper: the resolution floor(count^(1/3) + 1) (the paper's
  modeller chooses the divisions; this one is RenderPark's); the cell list
  box flags and the ray box cull of Figures 12 and 13 are not done.

Shared, read-only after construction: the index keeps its own copy of the
tree data it needs, and a query writes only to the workspace and the test
it is given.

The cpp query steps are templates over the exact test type
(`GridSpatialIndex.txx`, `queryWith<Test>`); here they are generic methods
over `T extends PrimitiveRayTest`, with the same traversal (the JIT, not the
compiler, decides about inlining the test).
*/
public final class GridSpatialIndex extends SpatialIndex {
    public static final int MINIMUM_ITEMS_FOR_SUB_GRID = 10;
    public static final double DELTA_BOUND_FACTOR = 1e-4;

    private static final int PRIMITIVE_ITEM = 0;
    private static final int GROUP_ITEM = 1;
    private static final int GRID_ITEM = 2;

    // Smallest cell size and direction component the traversal divides by, and
    // the smallest enlargement of a box side (RenderPark's EPSILON)
    private static final double EPSILON = 1e-6;

    // Relative tolerance of the far end in a box/segment clip
    private static final double TOLERANCE_SCALE = 1.0 + 1e-6;

    // Parameter of the next cell boundary along an axis the ray does not cross
    private static final double NO_BOUNDARY = 1e300;

    private final int numberOfPrimitives;
    // Allocator of the frozen arrays below
    private final ArrayAllocator arrayAllocator;

    // Items, dense ids: kind and the primitive, group or grid they refer to
    private final int[] itemKind;
    private final int[] itemReference;

    // Grids: padded box (6 values), cells per axis, cell size (3 values),
    // first entry of the grid in cellStart (cells + 1 entries per grid)
    private final double[] gridBoxes;
    private final int[] gridResolution;
    private final double[] gridCellSizes;
    private final int[] gridFirstCell;
    private final int[] cellStart;
    private final int[] cellItems;

    // Groups used as items: padded box (6 values), bounded flag, members
    // (as in SpatialGroupTree.getMember) from groupFirstMember
    private final double[] groupBoxes;
    private final byte[] groupBounded;  // 1 when the group has a box (cpp char)
    private final int[] groupFirstMember;
    private final int[] groupMembers;

    /**
    @param tree the groups and the primitive boxes, unpadded (the index
    pads them by DELTA_BOUND_FACTOR); its root group must have a box, and
    only the primitives that are members of a group are indexed
    */
    public GridSpatialIndex(SpatialGroupTree tree)
    {
        this(tree, HeapArrayAllocator.getInstance());
    }

    /**
    The index with its arrays allocated by the given allocator.
    @param tree as in `GridSpatialIndex(tree)`
    @param inArrayAllocator allocator of the frozen arrays
    */
    public GridSpatialIndex(SpatialGroupTree tree, ArrayAllocator inArrayAllocator)
    {
        arrayAllocator = inArrayAllocator;
        numberOfPrimitives = tree.getNumberOfPrimitives();
        _GridSpatialIndexBuild build = new _GridSpatialIndexBuild();
        for ( int g = 0; g < tree.getNumberOfGroups(); g++ ) {
            double[] box = new double[6];
            for ( int k = 0; k < 6; k++ ) {
                box[k] = tree.getGroupBox(g, k);
            }
            double[] padded = new double[6];
            enlargedBox(box, padded);
            for ( int k = 0; k < 6; k++ ) {
                build.groupBoxes.add(padded[k]);
            }
            build.groupBounded.add(tree.isBounded(g));
            build.groupFirstMember.add(build.groupMembers.size());
            for ( int i = 0; i < tree.getNumberOfMembers(g); i++ ) {
                build.groupMembers.add(tree.getMember(g, i));
            }
        }
        build.groupFirstMember.add(build.groupMembers.size());

        buildGrid(build, tree, 0);

        // Frozen: the queries only read primitive arrays
        itemKind = toIntArray(arrayAllocator, build.itemKind);
        itemReference = toIntArray(arrayAllocator, build.itemReference);
        gridBoxes = toDoubleArray(arrayAllocator, build.gridBoxes);
        gridResolution = toIntArray(arrayAllocator, build.gridResolution);
        gridCellSizes = toDoubleArray(arrayAllocator, build.gridCellSizes);
        gridFirstCell = toIntArray(arrayAllocator, build.gridFirstCell);
        cellStart = toIntArray(arrayAllocator, build.cellStart);
        cellItems = toIntArray(arrayAllocator, build.cellItems);
        groupBoxes = toDoubleArray(arrayAllocator, build.groupBoxes);
        groupBounded = toUint8Array(arrayAllocator, build.groupBounded);
        groupFirstMember = toIntArray(arrayAllocator, build.groupFirstMember);
        groupMembers = toIntArray(arrayAllocator, build.groupMembers);
    }

    private static int[] toIntArray(ArrayAllocator allocator, ArrayList<Integer> values)
    {
        int[] array = allocator.allocateInt32(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = values.get(i);
        }
        return array;
    }

    private static double[] toDoubleArray(ArrayAllocator allocator, ArrayList<Double> values)
    {
        double[] array = allocator.allocateFloat64(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = values.get(i);
        }
        return array;
    }

    private static byte[] toUint8Array(ArrayAllocator allocator, ArrayList<Boolean> values)
    {
        byte[] array = allocator.allocateUint8(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(values.get(i) ? 1 : 0);
        }
        return array;
    }

    private static double component(Vector3Dd v, int k)
    {
        return k == 0 ? v.x() : (k == 1 ? v.y() : v.z());
    }

    private static boolean outOfBox(double[] box, double[] p)
    {
        for ( int k = 0; k < 3; k++ ) {
            if ( p[k] < box[k] || p[k] > box[3 + k] ) {
                return true;
            }
        }
        return false;
    }

    /**
    The box enlarged on each side by DELTA_BOUND_FACTOR of its size along that
    axis, and by at least EPSILON
    */
    private static void enlargedBox(double[] box, double[] out)
    {
        for ( int k = 0; k < 3; k++ ) {
            double delta = (box[3 + k] - box[k]) * DELTA_BOUND_FACTOR;
            if ( delta < EPSILON ) {
                delta = EPSILON;
            }
            out[k] = box[k] - delta;
            out[3 + k] = box[3 + k] + delta;
        }
    }

    /** Index of the cell holding coordinate p along one axis, clamped to the grid */
    private static int cellCoordinate(double p, double lo, double size, int resolution)
    {
        int v = size < EPSILON ? 0 : (int)((p - lo) / size);
        if ( v < 0 ) {
            v = 0;
        }
        if ( v >= resolution ) {
            v = resolution - 1;
        }
        return v;
    }

    private static int newItem(_GridSpatialIndexBuild build, int kind, int reference)
    {
        build.itemKind.add(kind);
        build.itemReference.add(reference);
        return build.itemKind.size() - 1;
    }

    private static double[] primitiveBox(SpatialGroupTree tree, int member)
    {
        double[] box = new double[6];
        for ( int k = 0; k < 6; k++ ) {
            box[k] = tree.getPrimitiveBoxes().get(6 * member + k);
        }
        return box;
    }

    /**
    Builds the grid over a group (and, recursively, its sub grids) and returns
    its id
    */
    private static int buildGrid(_GridSpatialIndexBuild build, SpatialGroupTree tree, int group)
    {
        final int grid = build.gridResolution.size();
        final int count = tree.getPrimitiveCount(group);
        final int resolution = (int)(Math.floor(Math.pow((double)count, 0.33333) + 1.0));

        for ( int k = 0; k < 6; k++ ) {
            build.gridBoxes.add(build.groupBoxes.get(6 * group + k));
        }
        build.gridResolution.add(resolution);
        for ( int k = 0; k < 3; k++ ) {
            build.gridCellSizes.add((build.gridBoxes.get(6 * grid + 3 + k) - build.gridBoxes.get(6 * grid + k)) / resolution);
        }
        build.gridFirstCell.add(0);

        final int numberOfCells = resolution * resolution * resolution;
        @SuppressWarnings("unchecked")
        ArrayList<Integer>[] cells = (ArrayList<Integer>[])new ArrayList[numberOfCells];
        for ( int c = 0; c < numberOfCells; c++ ) {
            cells[c] = null;
        }

        if ( resolution == 1 ) {
            insert(build, tree, grid, cells, group);
        }
        else {
            // The group of a grid never fits in one of its cells (unless its box
            // is degenerate, where this avoids an endless recursion)
            for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
                final int member = tree.getMember(group, i);
                if ( SpatialGroupTree.isGroupMember(member) ) {
                    insert(build, tree, grid, cells, SpatialGroupTree.memberGroup(member));
                }
                else {
                    insertItem(build, grid, cells, newItem(build, PRIMITIVE_ITEM, member), primitiveBox(tree, member));
                }
            }
        }

        build.gridFirstCell.set(grid, build.cellStart.size());
        for ( int c = 0; c < numberOfCells; c++ ) {
            build.cellStart.add(build.cellItems.size());
            if ( cells[c] != null ) {
                for ( int i = 0; i < cells[c].size(); i++ ) {
                    build.cellItems.add(cells[c].get(i));
                }
                cells[c] = null;
            }
        }
        build.cellStart.add(build.cellItems.size());
        return grid;
    }

    private static boolean fitsInCell(_GridSpatialIndexBuild build, SpatialGroupTree tree, int grid, int group)
    {
        if ( !tree.isBounded(group) ) {
            return false;
        }
        for ( int k = 0; k < 3; k++ ) {
            if ( tree.getGroupBox(group, 3 + k) - tree.getGroupBox(group, k) > build.gridCellSizes.get(3 * grid + k) ) {
                return false;
            }
        }
        return true;
    }

    /**
    Puts a member group into a grid: as one item when it fits in a cell (a sub
    grid when it is large enough), otherwise member by member
    */
    private static void insert(_GridSpatialIndexBuild build, SpatialGroupTree tree, int grid, ArrayList<Integer>[] cells, int group)
    {
        if ( fitsInCell(build, tree, grid, group) ) {
            if ( tree.getPrimitiveCount(group) >= MINIMUM_ITEMS_FOR_SUB_GRID ) {
                final int subGrid = buildGrid(build, tree, group);
                double[] box = new double[6];
                for ( int k = 0; k < 6; k++ ) {
                    box[k] = build.gridBoxes.get(6 * subGrid + k);
                }
                insertItem(build, grid, cells, newItem(build, GRID_ITEM, subGrid), box);
            }
            else {
                double[] box = new double[6];
                for ( int k = 0; k < 6; k++ ) {
                    box[k] = tree.getGroupBox(group, k);
                }
                insertItem(build, grid, cells, newItem(build, GROUP_ITEM, group), box);
            }
            return;
        }

        for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
            final int member = tree.getMember(group, i);
            if ( SpatialGroupTree.isGroupMember(member) ) {
                insert(build, tree, grid, cells, SpatialGroupTree.memberGroup(member));
            }
            else {
                insertItem(build, grid, cells, newItem(build, PRIMITIVE_ITEM, member), primitiveBox(tree, member));
            }
        }
    }

    /** Lists an item in every cell its enlarged box overlaps */
    private static void insertItem(_GridSpatialIndexBuild build, int grid, ArrayList<Integer>[] cells, int item, double[] box)
    {
        double[] padded = new double[6];
        enlargedBox(box, padded);
        final int resolution = build.gridResolution.get(grid);
        int[] lo = new int[3];
        int[] hi = new int[3];
        for ( int k = 0; k < 3; k++ ) {
            lo[k] = cellCoordinate(padded[k], build.gridBoxes.get(6 * grid + k), build.gridCellSizes.get(3 * grid + k), resolution);
            hi[k] = cellCoordinate(padded[3 + k], build.gridBoxes.get(6 * grid + k), build.gridCellSizes.get(3 * grid + k), resolution);
        }
        for ( int a = lo[0]; a <= hi[0]; a++ ) {
            for ( int b = lo[1]; b <= hi[1]; b++ ) {
                for ( int c = lo[2]; c <= hi[2]; c++ ) {
                    final int cell = (a * resolution + b) * resolution + c;
                    if ( cells[cell] == null ) {
                        cells[cell] = new ArrayList<>();
                    }
                    cells[cell].add(item);
                }
            }
        }
    }

    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocator;
    }

    /**
    Bytes of the index, for memory accounting (`Entity.getSizeInBytes`): its
    frozen arrays and its fixed fields
    @return size in bytes
    */
    public int getSizeInBytes()
    {
        return (itemKind.length + itemReference.length + gridResolution.length +
            gridFirstCell.length + cellStart.length + cellItems.length +
            groupFirstMember.length + groupMembers.length) * Entity.INT_SIZE_IN_BYTES +
            (gridBoxes.length + gridCellSizes.length + groupBoxes.length) * Entity.DOUBLE_SIZE_IN_BYTES +
            groupBounded.length * Entity.BYTE_SIZE_IN_BYTES +
            Entity.INT_SIZE_IN_BYTES + 13 * Entity.POINTER_SIZE_IN_BYTES;
    }

    @Override
    public int getNumberOfPrimitives()
    {
        return numberOfPrimitives;
    }

    @Override
    public int getWorkspaceSize()
    {
        return getNumberOfItems();
    }

    public int getNumberOfGrids()
    {
        return gridResolution.length;
    }

    public int getNumberOfItems()
    {
        return itemKind.length;
    }

    /** Cells per axis of a grid; grid 0 is the top level grid */
    public int getResolution(int grid)
    {
        return gridResolution[grid];
    }

    /**
    Clips the segment [minimumT, maximumT] of the ray to a box, as RenderPark's
    box test does, and gives the parameter where the segment enters it
    @param entryT one-element output holder
    */
    private boolean segmentEntry(double[] box, Ray ray, double minimumT, double maximumT, double[] entryT)
    {
        double nearT = minimumT;
        double farT = maximumT;
        for ( int k = 0; k < 3; k++ ) {
            final double origin = component(ray.getOrigin(), k);
            final double direction = component(ray.getDirection(), k);
            if ( direction == 0.0 ) {
                if ( origin < box[k] || origin > box[3 + k] ) {
                    return false;
                }
                continue;
            }
            double entry = (box[k] - origin) / direction;
            double exit = (box[3 + k] - origin) / direction;
            if ( entry > exit ) {
                final double swap = entry;
                entry = exit;
                exit = swap;
            }
            if ( exit < nearT ) {
                return false;
            }
            if ( entry > nearT ) {
                nearT = entry;
            }
            if ( exit < farT ) {
                farT = exit;
            }
            if ( !(nearT <= farT * TOLERANCE_SCALE) ) {
                return false;
            }
        }

        if ( nearT == minimumT ) {
            if ( !(farT < maximumT) ) {
                return false;
            }
            entryT[0] = farT;
            return true;
        }
        if ( !(nearT < maximumT) ) {
            return false;
        }
        entryT[0] = nearT;
        return true;
    }

    /** Six values of a box list from `6 * index` */
    private static double[] boxAt(double[] boxes, int index)
    {
        double[] box = new double[6];
        for ( int k = 0; k < 6; k++ ) {
            box[k] = boxes[6 * index + k];
        }
        return box;
    }

    /** Accumulated state of one query (cpp reference parameters) */
    private static final class QueryState {
        double bestT;
        SpatialQueryResult result = new SpatialQueryResult();
        long tests;
        final double[] hitT = new double[1];
    }

    private <T extends PrimitiveRayTest> boolean testGroup(
        int group,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        QueryState state)
    {
        if ( groupBounded[group] != 0 ) {
            final double[] box = boxAt(groupBoxes, group);
            double[] p = new double[3];
            for ( int k = 0; k < 3; k++ ) {
                p[k] = component(ray.getOrigin(), k) + minimumT * component(ray.getDirection(), k);
            }
            double[] entryT = new double[1];
            if ( outOfBox(box, p) && !segmentEntry(box, ray, minimumT, state.bestT, entryT) ) {
                return false;
            }
        }

        boolean accepted = false;
        for ( int i = groupFirstMember[group]; i < groupFirstMember[group + 1]; i++ ) {
            final int member = groupMembers[i];
            boolean hit;
            if ( SpatialGroupTree.isGroupMember(member) ) {
                hit = testGroup(SpatialGroupTree.memberGroup(member), ray, minimumT, anyHit, test, state);
            }
            else {
                state.tests++;
                hit = test.test(member, minimumT, state.bestT, state.hitT);
                if ( hit ) {
                    state.bestT = state.hitT[0];
                    state.result = new SpatialQueryResult(member, state.hitT[0]);
                }
            }
            if ( hit ) {
                accepted = true;
                if ( anyHit ) {
                    return true;
                }
            }
        }
        return accepted;
    }

    private <T extends PrimitiveRayTest> boolean testItem(
        int item,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        SpatialIndexWorkspace workspace,
        QueryState state)
    {
        final int reference = itemReference[item];
        if ( itemKind[item] == PRIMITIVE_ITEM ) {
            state.tests++;
            if ( test.test(reference, minimumT, state.bestT, state.hitT) ) {
                state.bestT = state.hitT[0];
                state.result = new SpatialQueryResult(reference, state.hitT[0]);
                return true;
            }
            return false;
        }
        if ( itemKind[item] == GROUP_ITEM ) {
            return testGroup(reference, ray, minimumT, anyHit, test, state);
        }
        long[] visits = {0};
        final boolean hit = traverseGrid(reference, ray, minimumT, anyHit, test, workspace, state, visits);
        workspace.addNodeVisits(visits[0]);
        return hit;
    }

    /**
    Walk of one grid, [SNYD1987] Figures 9 and 10: enter the grid, then visit
    the cells the ray crosses in order, stepping each time along the axis whose
    next cell boundary is closest.
    @param visits one-element accumulator
    */
    private <T extends PrimitiveRayTest> boolean traverseGrid(
        int grid,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        SpatialIndexWorkspace workspace,
        QueryState state,
        long[] visits)
    {
        final double[] box = boxAt(gridBoxes, grid);
        final int resolution = gridResolution[grid];
        final double[] cellSize = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            cellSize[k] = gridCellSizes[3 * grid + k];
        }
        final boolean mailbox = workspace.getNumberOfPrimitives() >= getNumberOfItems();

        // Where the ray enters the grid
        double t0 = minimumT;
        double[] p = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            p[k] = component(ray.getOrigin(), k) + t0 * component(ray.getDirection(), k);
        }
        if ( outOfBox(box, p) ) {
            double[] entryT = {t0};
            if ( !segmentEntry(box, ray, minimumT, state.bestT, entryT) ) {
                return false;
            }
            t0 = entryT[0];
            for ( int k = 0; k < 3; k++ ) {
                p[k] = component(ray.getOrigin(), k) + t0 * component(ray.getDirection(), k);
            }
        }

        // The cell it enters, and the parameters of the next cell boundaries
        int[] g = new int[3];
        int[] step = new int[3];
        int[] out = new int[3];
        double[] tDelta = new double[3];
        double[] tNext = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            g[k] = cellCoordinate(p[k], box[k], cellSize[k], resolution);
            final double direction = component(ray.getDirection(), k);
            if ( Math.abs(direction) > EPSILON ) {
                if ( direction > 0.0 ) {
                    tDelta[k] = cellSize[k] / direction;
                    tNext[k] = t0 + ((g[k] + 1) * cellSize[k] + box[k] - p[k]) / direction;
                    step[k] = 1;
                    out[k] = resolution;
                }
                else {
                    tDelta[k] = cellSize[k] / -direction;
                    tNext[k] = t0 + (g[k] * cellSize[k] + box[k] - p[k]) / direction;
                    step[k] = -1;
                    out[k] = -1;
                }
            }
            else {
                tDelta[k] = 0.0;
                tNext[k] = NO_BOUNDARY;
                step[k] = 0;
                out[k] = 0;
            }
        }

        final int firstCell = gridFirstCell[grid];
        boolean accepted = false;
        boolean inGrid;
        do {
            visits[0]++;
            final int cell = firstCell + (g[0] * resolution + g[1]) * resolution + g[2];
            for ( int i = cellStart[cell]; i < cellStart[cell + 1]; i++ ) {
                final int item = cellItems[i];
                if ( !mailbox || workspace.firstVisit(item) ) {
                    if ( testItem(item, ray, minimumT, anyHit, test, workspace, state) ) {
                        accepted = true;
                    }
                }
            }

            int k = 2;
            if ( tNext[0] <= tNext[1] && tNext[0] <= tNext[2] ) {
                k = 0;
            }
            else if ( tNext[1] <= tNext[2] ) {
                k = 1;
            }
            g[k] += step[k];
            t0 = tNext[k];
            tNext[k] += tDelta[k];
            inGrid = g[k] != out[k];
        } while ( inGrid && t0 <= state.bestT );

        return accepted;
    }

    @Override
    public SpatialQueryResult query(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        PrimitiveRayTest test,
        SpatialIndexWorkspace workspace)
    {
        return queryWith(ray, minimumT, maximumT, mode, test, workspace);
    }

    /**
    `query` with the exact test given by its own type: the same traversal
    (cpp `GridSpatialIndex.txx`, a template so that a final test class is
    inlined); `query` is this method for `PrimitiveRayTest`.
    */
    public <T extends PrimitiveRayTest> SpatialQueryResult queryWith(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        T test,
        SpatialIndexWorkspace workspace)
    {
        QueryState state = new QueryState();
        if ( getNumberOfItems() == 0 ) {
            return state.result;
        }
        if ( workspace.getNumberOfPrimitives() >= getNumberOfItems() ) {
            workspace.beginMailboxQuery();
        }
        state.bestT = maximumT;
        state.tests = 0;
        long[] visits = {0};
        traverseGrid(0, ray, minimumT, mode == SpatialQueryMode.ANY_HIT, test, workspace, state, visits);
        workspace.addNodeVisits(visits[0]);
        workspace.addPrimitiveTests(state.tests);
        return state.result;
    }

    /** Lists grown by the constructor, frozen into the arrays of the index
    at its end (cpp: the same lists) */
    private static final class _GridSpatialIndexBuild {
        final ArrayList<Integer> itemKind = new ArrayList<>();
        final ArrayList<Integer> itemReference = new ArrayList<>();
        final ArrayList<Double> gridBoxes = new ArrayList<>();
        final ArrayList<Integer> gridResolution = new ArrayList<>();
        final ArrayList<Double> gridCellSizes = new ArrayList<>();
        final ArrayList<Integer> gridFirstCell = new ArrayList<>();
        final ArrayList<Integer> cellStart = new ArrayList<>();
        final ArrayList<Integer> cellItems = new ArrayList<>();
        final ArrayList<Double> groupBoxes = new ArrayList<>();
        final ArrayList<Boolean> groupBounded = new ArrayList<>();
        final ArrayList<Integer> groupFirstMember = new ArrayList<>();
        final ArrayList<Integer> groupMembers = new ArrayList<>();
    }
}
