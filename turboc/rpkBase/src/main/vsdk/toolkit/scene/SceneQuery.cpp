#include <string.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/Compound.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/scene/SceneFaceRayTest.h"
#include "vsdk/toolkit/scene/SceneQuery.h"

static void
boxValues(const AxisAlignedBoundingBox &box, double *values) {
    values[0] = box.getMin().x();
    values[1] = box.getMin().y();
    values[2] = box.getMin().z();
    values[3] = box.getMax().x();
    values[4] = box.getMax().y();
    values[5] = box.getMax().z();
}

/**
Adds the members of a geometry of the cluster hierarchy to its group, in the
order the legacy grid visits them: the children of a compound, the patches
(as their face indices) of any other geometry
*/
static void
addMembers(SpatialGroupTree *tree, const int group, const RpkGeometry *geometry) {
    if ( geometry->isCompound() ) {
        const ArrayList<RpkGeometry *> *children = ((const Compound *)(geometry))->children;
        for ( int i = 0; children != NULL && i < children->size(); i++ ) {
            const RpkGeometry *child = children->get(i);
            double box[6];
            boxValues(child->boundingBox, box);
            addMembers(tree, tree->addGroup(group, child->bounded ? box : NULL), child);
        }
        return;
    }
    const ArrayList<Patch *> *patches = RpkGeometry::patchListReference(geometry);
    for ( int i = 0; patches != NULL && i < patches->size(); i++ ) {
        tree->addPrimitive(group, patches->get(i)->getFaceIndex());
    }
}

SceneQuery::SceneQuery(const Scene *inScene, const SceneAccelerationMethod inMethod):
    scene(inScene),
    method(inMethod),
    legacyGrid(NULL),
    index(NULL)
{
    if ( method == LEGACY_VOXEL_ACCELERATION ) {
        legacyGrid = new VoxelGrid(scene->clusteredRootGeometry);
    } else {
        index = buildIndex(*scene, method);
    }
}

SceneQuery::~SceneQuery() {
    delete legacyGrid;
    legacyGrid = NULL;
    delete index;
    index = NULL;
}

SpatialIndex *
SceneQuery::buildIndex(const Scene &scene, const SceneAccelerationMethod method) {
    const FaceBoundsTable *faceBounds = scene.getFaceBounds();
    const int numberOfFaces = faceBounds->getNumberOfFaces();

    if ( method == BRUTE_FORCE_ACCELERATION ) {
        return new LinearSpatialIndex(numberOfFaces);
    }

    if ( method == WALD2007_ACCELERATION ) {
        ArrayList<double> boxes(6L * numberOfFaces);
        for ( int i = 0; i < numberOfFaces; i++ ) {
            const AxisAlignedBoundingBox &box = faceBounds->get(i);
            const double extent = box.maxExtent();
            double low[3];
            double high[3];
            low[0] = box.getMin().x();
            low[1] = box.getMin().y();
            low[2] = box.getMin().z();
            high[0] = box.getMax().x();
            high[1] = box.getMax().y();
            high[2] = box.getMax().z();
            const double tolerance = scene.getFace(i)->getTolerance();
            int axis;
            for ( axis = 0; axis < 3; axis++ ) {
                const double magnitude = Math::max(Math::abs(low[axis]), Math::abs(high[axis]));
                const double padding = tolerance + 1e-4 * extent + 1e-5 * magnitude;
                boxes.add(low[axis] - padding);
            }
            for ( axis = 0; axis < 3; axis++ ) {
                const double magnitude = Math::max(Math::abs(low[axis]), Math::abs(high[axis]));
                const double padding = tolerance + 1e-4 * extent + 1e-5 * magnitude;
                boxes.add(high[axis] + padding);
            }
        }
        return new BinnedSahSpatialIndex(boxes, ArrayList<int>());
    }

    if ( method == VOXEL_ACCELERATION ) {
        ArrayList<double> rawBoxes(6L * numberOfFaces);
        for ( int i = 0; i < numberOfFaces; i++ ) {
            double box[6];
            boxValues(faceBounds->get(i), box);
            for ( int k = 0; k < 6; k++ ) {
                rawBoxes.add(box[k]);
            }
        }
        const RpkGeometry *root = scene.clusteredRootGeometry;
        double rootBox[6];
        boxValues(root->boundingBox, rootBox);
        SpatialGroupTree tree(rawBoxes, rootBox);
        addMembers(&tree, 0, root);
        return new GridSpatialIndex(tree);
    }

    return NULL;
}

const char *
SceneQuery::methodName(const SceneAccelerationMethod method) {
    switch ( method ) {
        case LEGACY_VOXEL_ACCELERATION:
            return "legacy";
        case VOXEL_ACCELERATION:
            return "voxel";
        case WALD2007_ACCELERATION:
            return "wald2007";
        case BRUTE_FORCE_ACCELERATION:
            return "bruteforce";
    }
    return "unknown";
}

bool
SceneQuery::methodFromName(const char *name, SceneAccelerationMethod *method) {
    static const SceneAccelerationMethod METHODS[] = {
        LEGACY_VOXEL_ACCELERATION,
        VOXEL_ACCELERATION,
        WALD2007_ACCELERATION,
        BRUTE_FORCE_ACCELERATION
    };
    if ( name == NULL ) {
        return false;
    }
    for ( int i = 0; i < 4; i++ ) {
        if ( strcmp(name, methodName(METHODS[i])) == 0 ) {
            *method = METHODS[i];
            return true;
        }
    }
    return false;
}

RpkRayHit *
SceneQuery::intersect(
    Ray *ray,
    const double minimumDistance,
    double *maximumDistance,
    const int hitFlags,
    RpkRayHit *hitStore,
    const RayExclusionSet &exclusions,
    SceneQueryWorkspace *workspace) const
{
    if ( legacyGrid != NULL ) {
        return legacyGrid->gridIntersect(
            ray, minimumDistance, maximumDistance, hitFlags, hitStore, exclusions, workspace->getLegacyWorkspace());
    }

    SceneFaceRayTest test(*scene, ray, hitFlags, exclusions, hitStore);
    const Ray indexRay = Ray::fromAffine(
        Vector3Dd(ray->getOrigin().x(), ray->getOrigin().y(), ray->getOrigin().z()),
        Vector3Dd(ray->getDirection().x(), ray->getDirection().y(), ray->getDirection().z()));
    const SpatialQueryMode::Value mode = (hitFlags & ANY) != 0
        ? SpatialQueryMode::ANY_HIT : SpatialQueryMode::CLOSEST_HIT;
    const SpatialQueryResult result = index->query(
        indexRay, minimumDistance, *maximumDistance, mode, test, *workspace->getIndexWorkspace());
    if ( !result.hasHit() ) {
        return NULL;
    }
    *maximumDistance = ((double)(result.getParameter()));
    return hitStore;
}

SceneQueryWorkspace::SceneQueryWorkspace(const SceneQuery &query):
    legacyWorkspace(NULL),
    indexWorkspace(NULL),
    rayStatistics(NULL)
{
    if ( query.getLegacyGrid() != NULL ) {
        legacyWorkspace = new VoxelGridWorkspace(query.getLegacyGrid()->getNumberOfItems());
    } else {
        indexWorkspace = new SpatialIndexWorkspace(query.getIndex()->getWorkspaceSize());
    }
}

SceneQueryWorkspace::~SceneQueryWorkspace() {
    delete legacyWorkspace;
    legacyWorkspace = NULL;
    delete indexWorkspace;
    indexWorkspace = NULL;
}
