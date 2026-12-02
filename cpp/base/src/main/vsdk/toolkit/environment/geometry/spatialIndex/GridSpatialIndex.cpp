//= References:                                                             =
//= [SNYD1987] Snyder, John M. and Barr, Alan H. "Ray Tracing Complex       =
//=     Models Containing Surface Tessellations". SIGGRAPH '87, Computer    =
//=     Graphics 21(4), 1987, pp. 119-128.                                  =
//=     PDF: doc/references/[SNYD1987]_*.pdf                                =

#include "vsdk/toolkit/common/Entity.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"

#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.txx"

using namespace gridSpatialIndexDetail;

/** Lists grown by the constructor, frozen into the arrays of the index
at its end */
class _GridSpatialIndexBuild {
  public:
    java::ArrayList<int> itemKind;
    java::ArrayList<int> itemReference;
    java::ArrayList<double> gridBoxes;
    java::ArrayList<int> gridResolution;
    java::ArrayList<double> gridCellSizes;
    java::ArrayList<int> gridFirstCell;
    java::ArrayList<int> cellStart;
    java::ArrayList<int> cellItems;
    java::ArrayList<double> groupBoxes;
    java::ArrayList<char> groupBounded;
    java::ArrayList<int> groupFirstMember;
    java::ArrayList<int> groupMembers;
};

/** The values of a build list, in an array of the allocator */
static void
freeze(ArrayAllocator *allocator, const java::ArrayList<int> &values, java::ArrayList<int> &outArray)
{
    allocator->allocateInt32(outArray, values.size());
    for ( long int i = 0; i < values.size(); i++ ) {
        outArray.get(i) = values.get(i);
    }
}

static void
freeze(ArrayAllocator *allocator, const java::ArrayList<double> &values, java::ArrayList<double> &outArray)
{
    allocator->allocateFloat64(outArray, values.size());
    for ( long int i = 0; i < values.size(); i++ ) {
        outArray.get(i) = values.get(i);
    }
}

static void
freeze(ArrayAllocator *allocator, const java::ArrayList<char> &values, java::ArrayList<char> &outArray)
{
    allocator->allocateUint8(outArray, values.size());
    for ( long int i = 0; i < values.size(); i++ ) {
        outArray.get(i) = values.get(i);
    }
}

GridSpatialIndex::GridSpatialIndex(const SpatialGroupTree &tree,
    ArrayAllocator *inArrayAllocator) :
    numberOfPrimitives(tree.getNumberOfPrimitives()),
    arrayAllocator(inArrayAllocator != nullptr ? inArrayAllocator :
        HeapArrayAllocator::getInstance()),
    itemKind(),
    itemReference(),
    gridBoxes(),
    gridResolution(),
    gridCellSizes(),
    gridFirstCell(),
    cellStart(),
    cellItems(),
    groupBoxes(),
    groupBounded(),
    groupFirstMember(),
    groupMembers()
{
    _GridSpatialIndexBuild build;
    for ( int g = 0; g < tree.getNumberOfGroups(); g++ ) {
        double box[6];
        for ( int k = 0; k < 6; k++ ) {
            box[k] = tree.getGroupBox(g, k);
        }
        double padded[6];
        enlargedBox(box, padded);
        for ( int k = 0; k < 6; k++ ) {
            build.groupBoxes.add(padded[k]);
        }
        build.groupBounded.add(tree.isBounded(g) ? 1 : 0);
        build.groupFirstMember.add(static_cast<int>(build.groupMembers.size()));
        for ( int i = 0; i < tree.getNumberOfMembers(g); i++ ) {
            build.groupMembers.add(tree.getMember(g, i));
        }
    }
    build.groupFirstMember.add(static_cast<int>(build.groupMembers.size()));

    buildGrid(build, tree, 0);

    // Frozen: the queries only read these arrays
    freeze(arrayAllocator, build.itemKind, itemKind);
    freeze(arrayAllocator, build.itemReference, itemReference);
    freeze(arrayAllocator, build.gridBoxes, gridBoxes);
    freeze(arrayAllocator, build.gridResolution, gridResolution);
    freeze(arrayAllocator, build.gridCellSizes, gridCellSizes);
    freeze(arrayAllocator, build.gridFirstCell, gridFirstCell);
    freeze(arrayAllocator, build.cellStart, cellStart);
    freeze(arrayAllocator, build.cellItems, cellItems);
    freeze(arrayAllocator, build.groupBoxes, groupBoxes);
    freeze(arrayAllocator, build.groupBounded, groupBounded);
    freeze(arrayAllocator, build.groupFirstMember, groupFirstMember);
    freeze(arrayAllocator, build.groupMembers, groupMembers);
}

ArrayAllocator *
GridSpatialIndex::getArrayAllocator() const
{
    return arrayAllocator;
}

int
GridSpatialIndex::getSizeInBytes() const
{
    return (int)(itemKind.size() + itemReference.size() + gridResolution.size() +
        gridFirstCell.size() + cellStart.size() + cellItems.size() +
        groupFirstMember.size() + groupMembers.size()) * Entity::INT_SIZE_IN_BYTES +
        (int)(gridBoxes.size() + gridCellSizes.size() + groupBoxes.size()) * Entity::DOUBLE_SIZE_IN_BYTES +
        (int)groupBounded.size() * Entity::BYTE_SIZE_IN_BYTES +
        Entity::INT_SIZE_IN_BYTES + 13 * Entity::POINTER_SIZE_IN_BYTES;
}

GridSpatialIndex::~GridSpatialIndex()
{
}

/**
The box enlarged on each side by DELTA_BOUND_FACTOR of its size along that
axis, and by at least EPSILON
*/
void
GridSpatialIndex::enlargedBox(const double *box, double *out)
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
int
GridSpatialIndex::cellCoordinate(const double p, const double lo, const double size, const int resolution)
{
    int v = size < EPSILON ? 0 : static_cast<int>((p - lo) / size);
    if ( v < 0 ) {
        v = 0;
    }
    if ( v >= resolution ) {
        v = resolution - 1;
    }
    return v;
}

int
GridSpatialIndex::newItem(_GridSpatialIndexBuild &build, const int kind, const int reference)
{
    build.itemKind.add(kind);
    build.itemReference.add(reference);
    return static_cast<int>(build.itemKind.size()) - 1;
}

/**
Builds the grid over a group (and, recursively, its sub grids) and returns
its id
*/
int
GridSpatialIndex::buildGrid(_GridSpatialIndexBuild &build, const SpatialGroupTree &tree, const int group)
{
    const int grid = static_cast<int>(build.gridResolution.size());
    const int count = tree.getPrimitiveCount(group);
    const int resolution = static_cast<int>(java::Math::floor(java::Math::pow(static_cast<double>(count), 0.33333) + 1.0));

    for ( int k = 0; k < 6; k++ ) {
        build.gridBoxes.add(build.groupBoxes.get(6 * group + k));
    }
    build.gridResolution.add(resolution);
    for ( int k = 0; k < 3; k++ ) {
        build.gridCellSizes.add((build.gridBoxes.get(6 * grid + 3 + k) - build.gridBoxes.get(6 * grid + k)) / resolution);
    }
    build.gridFirstCell.add(0);

    const int numberOfCells = resolution * resolution * resolution;
    java::ArrayList<int> **cells = new java::ArrayList<int> *[numberOfCells];
    for ( int c = 0; c < numberOfCells; c++ ) {
        cells[c] = nullptr;
    }

    if ( resolution == 1 ) {
        insert(build, tree, grid, cells, group);
    } else {
        // The group of a grid never fits in one of its cells (unless its box
        // is degenerate, where this avoids an endless recursion)
        for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
            const int member = tree.getMember(group, i);
            if ( SpatialGroupTree::isGroupMember(member) ) {
                insert(build, tree, grid, cells, SpatialGroupTree::memberGroup(member));
            } else {
                double box[6];
                for ( int k = 0; k < 6; k++ ) {
                    box[k] = tree.getPrimitiveBoxes().get(6 * member + k);
                }
                insertItem(build, grid, cells, newItem(build, PRIMITIVE_ITEM, member), box);
            }
        }
    }

    build.gridFirstCell.get(grid) = static_cast<int>(build.cellStart.size());
    for ( int c = 0; c < numberOfCells; c++ ) {
        build.cellStart.add(static_cast<int>(build.cellItems.size()));
        if ( cells[c] != nullptr ) {
            for ( long int i = 0; i < cells[c]->size(); i++ ) {
                build.cellItems.add((*cells[c]).get(i));
            }
            delete cells[c];
        }
    }
    build.cellStart.add(static_cast<int>(build.cellItems.size()));
    delete[] cells;
    return grid;
}

bool
GridSpatialIndex::fitsInCell(const _GridSpatialIndexBuild &build, const SpatialGroupTree &tree, const int grid, const int group)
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
void
GridSpatialIndex::insert(_GridSpatialIndexBuild &build, const SpatialGroupTree &tree, const int grid, java::ArrayList<int> **cells, const int group)
{
    if ( fitsInCell(build, tree, grid, group) ) {
        if ( tree.getPrimitiveCount(group) >= MINIMUM_ITEMS_FOR_SUB_GRID ) {
            const int subGrid = buildGrid(build, tree, group);
            double box[6];
            for ( int k = 0; k < 6; k++ ) {
                box[k] = build.gridBoxes.get(6 * subGrid + k);
            }
            insertItem(build, grid, cells, newItem(build, GRID_ITEM, subGrid), box);
        } else {
            double box[6];
            for ( int k = 0; k < 6; k++ ) {
                box[k] = tree.getGroupBox(group, k);
            }
            insertItem(build, grid, cells, newItem(build, GROUP_ITEM, group), box);
        }
        return;
    }

    for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
        const int member = tree.getMember(group, i);
        if ( SpatialGroupTree::isGroupMember(member) ) {
            insert(build, tree, grid, cells, SpatialGroupTree::memberGroup(member));
        } else {
            double box[6];
            for ( int k = 0; k < 6; k++ ) {
                box[k] = tree.getPrimitiveBoxes().get(6 * member + k);
            }
            insertItem(build, grid, cells, newItem(build, PRIMITIVE_ITEM, member), box);
        }
    }
}

/** Lists an item in every cell its enlarged box overlaps */
void
GridSpatialIndex::insertItem(const _GridSpatialIndexBuild &build, const int grid, java::ArrayList<int> **cells, const int item, const double *box)
{
    double padded[6];
    enlargedBox(box, padded);
    const int resolution = build.gridResolution.get(grid);
    int lo[3];
    int hi[3];
    for ( int k = 0; k < 3; k++ ) {
        lo[k] = cellCoordinate(padded[k], build.gridBoxes.get(6 * grid + k), build.gridCellSizes.get(3 * grid + k), resolution);
        hi[k] = cellCoordinate(padded[3 + k], build.gridBoxes.get(6 * grid + k), build.gridCellSizes.get(3 * grid + k), resolution);
    }
    for ( int a = lo[0]; a <= hi[0]; a++ ) {
        for ( int b = lo[1]; b <= hi[1]; b++ ) {
            for ( int c = lo[2]; c <= hi[2]; c++ ) {
                const int cell = (a * resolution + b) * resolution + c;
                if ( cells[cell] == nullptr ) {
                    cells[cell] = new java::ArrayList<int>();
                }
                cells[cell]->add(item);
            }
        }
    }
}

int
GridSpatialIndex::getNumberOfPrimitives() const
{
    return numberOfPrimitives;
}

int
GridSpatialIndex::getWorkspaceSize() const
{
    return getNumberOfItems();
}

int
GridSpatialIndex::getNumberOfGrids() const
{
    return static_cast<int>(gridResolution.size());
}

int
GridSpatialIndex::getNumberOfItems() const
{
    return static_cast<int>(itemKind.size());
}

int
GridSpatialIndex::getResolution(const int grid) const
{
    return gridResolution.get(grid);
}

/**
Clips the segment [minimumT, maximumT] of the ray to a box, as RenderPark's
box test does, and gives the parameter where the segment enters it
*/
bool
GridSpatialIndex::segmentEntry(const double *box, const Ray &ray, const double minimumT, const double maximumT, double *entryT) const
{
    double nearT = minimumT;
    double farT = maximumT;
    for ( int k = 0; k < 3; k++ ) {
        const double origin = component(ray.getOrigin(), k);
        const double direction = component(ray.getDirection(), k);
        if ( direction == 0.0 ) {
            if ( origin < box[k] || origin > box[3 + k] ) {
                return false;
            }
            continue;
        }
        double entry = (box[k] - origin) / direction;
        double exit = (box[3 + k] - origin) / direction;
        if ( entry > exit ) {
            const double swap = entry;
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
        *entryT = farT;
        return true;
    }
    if ( !(nearT < maximumT) ) {
        return false;
    }
    *entryT = nearT;
    return true;
}

SpatialQueryResult
GridSpatialIndex::query(
    const Ray &ray,
    const double minimumT,
    const double maximumT,
    const SpatialQueryMode mode,
    PrimitiveRayTest &test,
    SpatialIndexWorkspace &workspace) const
{
    return queryWith(ray, minimumT, maximumT, mode, test, workspace);
}
