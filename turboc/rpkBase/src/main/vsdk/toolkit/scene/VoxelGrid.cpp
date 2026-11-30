/**
Uniform voxel grid to optimize intersection operations

Ray-grid intersection: [SNYD1987] Snyder & Barr, SIGGRAPH '87, p123, with several
optimisations/enhancements from ray shade 4.0.6 by Graig Kolb, Stanford U
*/

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/skin/Compound.h"
#include "vsdk/toolkit/skin/PatchSet.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/skin/MinMaxBox.h"
#include "vsdk/toolkit/scene/VoxelGrid.h"

short
VoxelGrid::clampVoxel(const short v, const short max) {
    if (v < 0) {
        return 0;
    }
    if (v >= max) {
        return ((short)(max - 1));
    }
    return v;
}

bool
VoxelGrid::shouldSubdivide(const RpkGeometry *geometry) {
    return geometry->itemCount >= MINIMUM_ELEMENT_COUNT_PER_CELL;
}

/**
Constructs a recursive grid structure containing the whole geometry
*/
VoxelGrid::VoxelGrid(RpkGeometry *geometry):
    subGrids(NULL),
    items(NULL),
    root(this),
    xSize(),
    ySize(),
    zSize(),
    voxelSize(),
    volumeListsOfItems(NULL),
    gridItemPool(NULL),
    boundingBox(AxisAlignedBoundingBox::empty()),
    rayIntersectionBox(NULL)
{
    subGrids = new ArrayList<VoxelGrid *>();
    items = new ArrayList<VoxelData *>();
    countItems(geometry);
    build(geometry, 0);
}

VoxelGrid::VoxelGrid(RpkGeometry *geometry, VoxelGrid *inRoot, const int level):
    subGrids(NULL),
    items(NULL),
    root(inRoot),
    xSize(),
    ySize(),
    zSize(),
    voxelSize(),
    volumeListsOfItems(NULL),
    gridItemPool(NULL),
    boundingBox(AxisAlignedBoundingBox::empty()),
    rayIntersectionBox(NULL)
{
    build(geometry, level);
}

void
VoxelGrid::build(RpkGeometry *geometry, const int level) {
    const double p = Math::pow(geometry->itemCount, 0.33333) + 1;
    const short gridSize = ((short)(Math::floor(p)));
    System::err.printf("Setting %d volumeListsOfItems in %d^3 cells level %d voxel grid ... \n", geometry->itemCount, gridSize, level);

    putGeometryInsideVoxelGrid(geometry, gridSize, gridSize, gridSize, level + 1);
}

VoxelGrid::~VoxelGrid() {
    if ( root == this ) {
        freeVoxelGridElements();
    }
    if ( rayIntersectionBox != NULL ) {
        delete rayIntersectionBox;
        rayIntersectionBox = NULL;
    }
    for ( int i = 0; volumeListsOfItems != NULL && i < xSize * ySize * zSize; i++ ) {
        if ( volumeListsOfItems[i] != NULL ) {
            delete volumeListsOfItems[i];
        }
    }
    delete[] volumeListsOfItems;
    delete gridItemPool;
}

int
VoxelGrid::nextItemIndex() const {
    return root->items->size();
}

int
VoxelGrid::addItem(VoxelData *cell) {
    root->items->add(cell);
    return cell->getIndex();
}

void
VoxelGrid::addSubGrid(VoxelGrid *voxelGrid) {
    root->subGrids->add(voxelGrid);
}

int
VoxelGrid::getNumberOfItems() const {
    return root->items->size();
}

/**
Releases the items and the sub grid contents of the hierarchy. Called on the
root grid only
*/
void
VoxelGrid::freeVoxelGridElements() {
    if ( items != NULL ) {
        for ( int i = 0; i < items->size(); i++ ) {
            VoxelData *cell = items->get(i);
            if ( cell != NULL ) {
                delete cell;
            }
        }
        delete items;
        items = NULL;
    }

    if ( subGrids != NULL ) {
        for ( int i = 0; i < subGrids->size(); i++ ) {
            VoxelGrid *subGrid = subGrids->get(i);
            delete subGrid->gridItemPool;
            subGrid->gridItemPool = NULL;
            for ( int j = 0; j < subGrid->xSize * subGrid->ySize * subGrid->zSize; j++ ) {
                delete subGrid->volumeListsOfItems[j];
            }
            delete[] subGrid->volumeListsOfItems;
            subGrid->volumeListsOfItems = NULL;
        }
        delete subGrids;
        subGrids = NULL;
    }
}

/**
Number of patches below a geometry, stored in the itemCount of every geometry
of the hierarchy (RenderPark's GeomCountItems, called when the top level grid
is created): it sizes each grid and decides which geometries get a sub grid
*/
int
VoxelGrid::countItems(RpkGeometry *geometry) {
    int count = 0;
    if ( geometry->isCompound() ) {
        const ArrayList<RpkGeometry *> *children = ((const Compound *)(geometry))->children;
        for ( int i = 0; children != NULL && i < children->size(); i++ ) {
            count += countItems(children->get(i));
        }
    } else {
        const ArrayList<Patch *> *patches = RpkGeometry::patchListReference(geometry);
        count = patches != NULL ? ((int)(patches->size())) : 0;
    }
    geometry->itemCount = count;
    return count;
}

bool
VoxelGrid::isSmall(const AxisAlignedBoundingBox *bb) const {
    return bb->extent(0) <= voxelSize.x() &&
           bb->extent(1) <= voxelSize.y() &&
           bb->extent(2) <= voxelSize.z();
}

void
VoxelGrid::putItemInsideVoxelGrid(VoxelData *item, const AxisAlignedBoundingBox *itemBounds) const {

    const AxisAlignedBoundingBox boundaries = itemBounds->expandedByRelativeMargin(DELTA_BOUND_FACTOR, Numeric::EPSILON);

    Vector3Dd minVoxel = toVoxelClamped(boundaries.getMin());
    Vector3Dd maxVoxel = toVoxelClamped(boundaries.getMax());

    short minA = ((short)(minVoxel.x()));
    short minB = ((short)(minVoxel.y()));
    short minC = ((short)(minVoxel.z()));

    short maxA = ((short)(maxVoxel.x()));
    short maxB = ((short)(maxVoxel.y()));
    short maxC = ((short)(maxVoxel.z()));

    // Insert the current item in to all voxels that intersects with bounding box
    for ( short a = minA; a <= maxA; a++ ) {
        for ( short b = minB; b <= maxB; b++ ) {
            for ( short c = minC; c <= maxC; c++ ) {

                ArrayList<VoxelData *> **voxelList =
                        &volumeListsOfItems[cellIndexAddress(a, b, c)];

                if ( (*voxelList) == NULL ) {
                    (*voxelList) = new ArrayList<VoxelData *>(1);
                }

                if ( item != NULL ) {
                    (*voxelList)->add(item);
                }
            }
        }
    }
}

void
VoxelGrid::putPatchInsideVoxelGrid(Patch *patch) {
    AxisAlignedBoundingBox localBounds = AxisAlignedBoundingBox::empty();
    if ( patch->boundingBox != NULL ) {
        localBounds = *patch->boundingBox;
    } else {
        patch->computeAndGetBoundingBox(&localBounds);
    }

    VoxelData *voxelData = new VoxelData(patch, VOXEL_DATA_PATCH_MASK, nextItemIndex());
    putItemInsideVoxelGrid(voxelData, &localBounds);
    addItem(voxelData);
}

Vector3Dd
VoxelGrid::toVoxelClamped(const Vector3Dd &p) const {
    return Vector3Dd(
            clampVoxel(x2voxel(p.x()), xSize),
            clampVoxel(y2voxel(p.y()), ySize),
            clampVoxel(z2voxel(p.z()), zSize)
    );
}

void
VoxelGrid::insertGeometryAsVoxelData(RpkGeometry *geometry) {
    VoxelData *voxelData = new VoxelData(geometry, VOXEL_DATA_GEOMETRY_MASK, nextItemIndex());
    putItemInsideVoxelGrid(voxelData, &geometry->boundingBox);
    addItem(voxelData);
}

void
VoxelGrid::insertSubGrid(RpkGeometry *geometry, const int level) {
    VoxelGrid *subGrid = new VoxelGrid(geometry, root, level);
    VoxelData *voxelData = new VoxelData(subGrid, VOXEL_DATA_GRID_MASK, nextItemIndex());

    putItemInsideVoxelGrid(voxelData, &subGrid->boundingBox);

    addSubGrid(subGrid);
    addItem(voxelData);
}

void
VoxelGrid::processCompoundGeometry(RpkGeometry *geometry, const int level) {
    const ArrayList<RpkGeometry *> *geometryList = ((const Compound *)(geometry))->children;

    for ( int i = 0; geometryList != NULL && i < geometryList->size(); i++ ) {
        putSubGeometryInsideVoxelGrid(geometryList->get(i), level);
    }
}

void
VoxelGrid::processPatches(RpkGeometry *geometry) {
    const ArrayList<Patch *> *patches =
            RpkGeometry::patchListReference(geometry);

    for ( int i = 0; patches != NULL && i < patches->size(); i++) {
        putPatchInsideVoxelGrid(patches->get(i));
    }
}

void
VoxelGrid::putSubGeometryInsideVoxelGrid(RpkGeometry *geometry, const int level) {
    if ( isSmall(&geometry->boundingBox) ) {
        if ( shouldSubdivide(geometry) ) {
            insertSubGrid(geometry, level);
        } else {
            insertGeometryAsVoxelData(geometry);
        }
        return;
    }

    if ( geometry->isCompound() ) {
        processCompoundGeometry(geometry, level);
        return;
    }
    processPatches(geometry);
}

void
VoxelGrid::putGeometryInsideVoxelGrid(RpkGeometry *geometry, const short na, const short nb, const short nc, const int level) {
    if ( na <= 0 || nb <= 0 || nc <= 0 ) {
        Logger::reportMessage("VoxelGrid", Logger::ERROR, "VoxelGrid::putGeometryInsideVoxelGrid", "Invalid grid dimensions");
        System::exit(1);
    }

    // Enlarge the getBoundingBox by a small amount
    boundingBox = geometry->boundingBox.expandedByRelativeMargin(DELTA_BOUND_FACTOR, Numeric::EPSILON);
    if ( rayIntersectionBox == NULL ) {
        rayIntersectionBox = new MinMaxBox(&boundingBox);
    } else {
        rayIntersectionBox->updateFromBoundingBox(&boundingBox);
    }
    xSize = na;
    ySize = nb;
    zSize = nc;

    voxelSize = Vector3Dd(
        boundingBox.extent(0) / ((double)(na)),
        boundingBox.extent(1) / ((double)(nb)),
        boundingBox.extent(2) / ((double)(nc)));

    volumeListsOfItems = new ArrayList<VoxelData *> *[na * nb * nc]();
    gridItemPool = NULL;
    for ( int i = 0; i < na * nb * nc; i++ ) {
        volumeListsOfItems[i] = NULL;
    }
    putSubGeometryInsideVoxelGrid(geometry, level);
}

/**
Compute t0, ray's minimal intersection with the whole grid and
position P of this intersection. Returns true if the grid getBoundingBox are
intersected and false if the ray passes along the voxel grid
*/
bool
VoxelGrid::gridBoundsIntersect(
    const Ray *ray,
    double minimumDistance,
    double maximumDistance,
    /*OUT*/ double *t0,
    Vector3Dd *position) const
{
    *t0 = minimumDistance;
    *position = ray->getOrigin().add(ray->getDirection().multiply(((double)(*t0))));
    if ( !boundingBox.containsPointWithTolerance(*position, 0.0) ) {
        *t0 = maximumDistance;
        if ( !rayIntersectionBox->intersect(ray, minimumDistance, t0) ) {
            return false;
        }
        *position = ray->getOrigin().add(ray->getDirection().multiply(((double)(*t0))));
    }

    return true;
}

/**
Initializes grid tracing
*/
void
VoxelGrid::gridTraceSetup(
    const Ray *ray,
    const double t0,
    const Vector3Dd *P,
    int *g,
    Vector3Dd *tDelta,
    Vector3Dd *tNext,
    int *step,
    int *out) const
{
    // Compute the grid cell g where this intersection occurs
    g[0] = x2voxel(P->x());
    if ( g[0] >= xSize ) {
        g[0] = xSize - 1;
    }
    g[1] = y2voxel(P->y());
    if ( g[1] >= ySize ) {
        g[1] = ySize - 1;
    }
    g[2] = z2voxel(P->z());
    if ( g[2] >= zSize ) {
        g[2] = zSize - 1;
    }

    /*
    Setup X:
    tDelta->x is the distance increment along the ray to the adjacent
    voxel in X direction.
    tNext->x is the total distance from the ray origin to the next voxel
    in X direction.
    step[0] is either +1 or -1 according to the ray X direction.
    out[0] is -1 or xSize: the first x grid cell index outside the
    grid.
    */
    if ( Math::abs(ray->getDirection().x()) > VSDK::EPSILON ) {
        if ( ray->getDirection().x() > 0.0 ) {
            *tDelta = tDelta->withX(voxelSize.x() / ray->getDirection().x());
            *tNext = tNext->withX(t0 + (voxel2x(((double)(g[0])) + 1) - P->x()) / ray->getDirection().x());
            step[0] = 1;
            out[0] = xSize;
        } else {
            *tDelta = tDelta->withX(voxelSize.x() / -ray->getDirection().x());
            *tNext = tNext->withX(t0 + (voxel2x(((double)(g[0]))) - P->x()) / ray->getDirection().x());
            step[0] = out[0] = -1;
        }
    } else {
        *tDelta = tDelta->withX(0.0);
        *tNext = tNext->withX(Double::MAX_VALUE);
    }

    // Setup Y:
    if ( Math::abs(ray->getDirection().y()) > VSDK::EPSILON ) {
        if ( ray->getDirection().y() > 0.0 ) {
            *tDelta = tDelta->withY(voxelSize.y() / ray->getDirection().y());
            *tNext = tNext->withY(t0 + (voxel2y(((double)(g[1])) + 1) - P->y()) / ray->getDirection().y());
            step[1] = 1;
            out[1] = ySize;
        } else {
            *tDelta = tDelta->withY(voxelSize.y() / -ray->getDirection().y());
            *tNext = tNext->withY(t0 + (voxel2y(((double)(g[1]))) - P->y()) / ray->getDirection().y());
            step[1] = out[1] = -1;
        }
    } else {
        *tDelta = tDelta->withY(0.0);
        *tNext = tNext->withY(Double::MAX_VALUE);
    }

    // Setup Z:
    if ( Math::abs(ray->getDirection().z()) > VSDK::EPSILON ) {
        if ( ray->getDirection().z() > 0.0 ) {
            *tDelta = tDelta->withZ(voxelSize.z() / ray->getDirection().z());
            *tNext = tNext->withZ(t0 + (voxel2z(((double)(g[2])) + 1) - P->z()) / ray->getDirection().z());
            step[2] = 1;
            out[2] = zSize;
        } else {
            *tDelta = tDelta->withZ(voxelSize.z() / -ray->getDirection().z());
            *tNext = tNext->withZ(t0 + (voxel2z(((double)(g[2]))) - P->z()) / ray->getDirection().z());
            step[2] = out[2] = -1;
        }
    } else {
        *tDelta = tDelta->withZ(0.0);
        *tNext = tNext->withZ(Double::MAX_VALUE);
    }
}

/**
Advances to the next grid cell. Pre-condition: gridTraceSetup was called.
Returns false if the current voxel was the last voxel in the grid intersected by the ray
*/
bool
VoxelGrid::nextVoxel(double *t0, int *g, Vector3Dd *tNext, const Vector3Dd *tDelta, const int *step, const int *out) {
    int inGrid;

    if ( tNext->x() <= tNext->y() && tNext->x() <= tNext->z() ) {
        // tNext->x is smallest
        g[0] += step[0];
        *t0 = tNext->x();
        *tNext = tNext->withX(tNext->x() + tDelta->x());
        inGrid = g[0] - out[0]; // false if g[0]==out[0]
    } else if ( tNext->y() <= tNext->z() ) {
        // tNext->y is smallest
        g[1] += step[1];
        *t0 = tNext->y();
        *tNext = tNext->withY(tNext->y() + tDelta->y());
        inGrid = g[1] - out[1];
    } else {
        // tNext->z is smallest
        g[2] += step[2];
        *t0 = tNext->z();
        *tNext = tNext->withZ(tNext->z() + tDelta->z());
        inGrid = g[2] - out[2];
    }
    return inGrid;
}

/**
Finds the nearest intersection of the ray with an item (RpkGeometry or Patch) in
a voxel's item list. If there is an intersection, maximumDistance will contain
the distance to the intersection point measured from the ray origin
as usual. If there is no intersection, maximumDistance remains unmodified
*/
RpkRayHit *
VoxelGrid::voxelIntersect(
    const ArrayList<VoxelData *> *items,
    Ray *ray,
    const unsigned int counter,
    const double minimumDistance,
    double *maximumDistance,
    const int hitFlags,
    RpkRayHit *hitStore,
    const RayExclusionSet &exclusions,
    VoxelGridWorkspace *workspace)
{
    RpkRayHit *hit = NULL;

    for ( long i = 0; items != NULL && i < items->size(); i++ ) {
        const VoxelData *item = items->get(i);
        const int itemIndex = item->getIndex();
        if ( workspace->lastRayId(itemIndex) != counter ) {
            // Avoid testing objects multiple times
            RpkRayHit *h = NULL;
            if ( item->isPatch() ) {
                h = item->getPatch()->intersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions);
            } else if ( item->isGeom() ) {
                h = item->getGeometry()->discretizationIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, Numeric::EPSILON);
            } else if ( item->isGrid() ) {
                h = item->getVoxelGrid()->gridIntersect(ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, workspace);
            }
            if ( h ) {
                hit = h;
            }

            workspace->updateRayId(itemIndex, counter);
        }
    }

    return hit;
}

/**
Traces a ray through a voxel grid. Returns nearest intersection or NULL
*/
RpkRayHit *
VoxelGrid::gridIntersect(
    Ray *ray,
    double minimumDistance,
    double *maximumDistance,
    int hitFlags,
    RpkRayHit *hitStore,
    const RayExclusionSet &exclusions,
    VoxelGridWorkspace *workspace) const
{
    Vector3Dd tNext;
    Vector3Dd tDelta;
    Vector3Dd P;
    int step[3] = {0, 0, 0};
    int out[3] = {0};
    int g[3] = {0, 0, 0};
    RpkRayHit *hit = NULL;
    double t0;

    if ( !gridBoundsIntersect(ray, minimumDistance, *maximumDistance, &t0, &P) ) {
        return NULL;
    }

    gridTraceSetup(ray, t0, &P, g, &tDelta, &tNext, step, out);

    // Ray counter in order to avoid testing objects spanning several voxel grid cells multiple times
    const unsigned int counter = workspace->nextRayId();

    do {
        const ArrayList<VoxelData *> *list = volumeListsOfItems[cellIndexAddress(g[0], g[1], g[2])];
        if ( list != NULL ) {
            RpkRayHit *h = voxelIntersect(list, ray, counter, t0, maximumDistance, hitFlags, hitStore, exclusions, workspace);
            if ( h != NULL ) {
                hit = h;
            }
        }
    } while ( nextVoxel(&t0, g, &tNext, &tDelta, step, out) && t0 <= *maximumDistance );

    return hit;
}

void
VoxelGrid::print() const {
    System::out.printf("DX: %d, DY: %d, DZ: %d\n", xSize, ySize, zSize);

    for ( short z = 0; z < zSize; z++ ) {
        System::out.printf("Z level %d of %d\n", z + 1, zSize);

        for ( short y = 0; y < ySize; y++ ) {
            System::out.printf("  | ");
            for ( short x = 0; x < xSize; x++ ) {
                const ArrayList<VoxelData *> *list = volumeListsOfItems[cellIndexAddress(z, y, x)];
                if ( list == NULL ) {
                    System::out.printf("[  ]");
                } else {
                    System::out.printf("(%2ld)", list->size());
                }
                System::out.printf(" ");
            }
            System::out.printf(" |\n");
        }
    }
}
