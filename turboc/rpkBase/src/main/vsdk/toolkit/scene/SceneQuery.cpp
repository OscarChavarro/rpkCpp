#include <string.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/Compound.h"
#include "vsdk/toolkit/environment/scene/SceneRayQuery.h"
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
    preparedScene(),
    faces()
{
    if ( method == LEGACY_VOXEL_ACCELERATION ) {
        legacyGrid = new VoxelGrid(scene->clusteredRootGeometry);
    } else {
        prepare();
    }
}

SceneQuery::~SceneQuery() {
    delete legacyGrid;
    legacyGrid = NULL;
}

/**
Bakes the faces and the index of the method. The boxes of the faces are padded
by the face tolerance plus a relative margin, so that each contains every point
the face test may accept; the grid gets the unpadded boxes (it pads them as
RenderPark's grid did) and the cluster hierarchy as its tree of groups.
*/
void
SceneQuery::prepare() {
    const FaceBoundsTable *faceBounds = scene->getFaceBounds();
    const int numberOfFaces = faceBounds->getNumberOfFaces();
    int i;

    for ( i = 0; i < numberOfFaces; i++ ) {
        const AxisAlignedBoundingBox &bounds = faceBounds->get(i);
        const double extent = bounds.maxExtent();
        const double tolerance = scene->getFace(i)->getTolerance();
        double box[6];
        boxValues(bounds, box);
        for ( int axis = 0; axis < 3; axis++ ) {
            const double magnitude = Math::max(Math::abs(box[axis]), Math::abs(box[axis + 3]));
            const double padding = tolerance + 1e-4 * extent + 1e-5 * magnitude;
            box[axis] -= padding;
            box[axis + 3] += padding;
        }
        preparedScene.addPrimitive(0, box, i);
    }

    if ( method == VOXEL_ACCELERATION ) {
        ArrayList<double> rawBoxes(6L * numberOfFaces);
        for ( i = 0; i < numberOfFaces; i++ ) {
            double box[6];
            boxValues(faceBounds->get(i), box);
            for ( int k = 0; k < 6; k++ ) {
                rawBoxes.add(box[k]);
            }
        }
        const RpkGeometry *root = scene->clusteredRootGeometry;
        double rootBox[6];
        boxValues(root->boundingBox, rootBox);
        SpatialGroupTree tree(rawBoxes, rootBox);
        addMembers(&tree, 0, root);
        preparedScene.buildGridIndex(tree);
    } else {
        preparedScene.buildIndex(method == WALD2007_ACCELERATION
            ? SceneIndexMethod::WALD2007_BINNED_SAH : SceneIndexMethod::BRUTE_FORCE);
    }
    // In the order of the leaves, so a leaf is a range of the table
    for ( i = 0; i < numberOfFaces; i++ ) {
        faces.addFace(scene->getFace(preparedScene.getPrimitiveAt(i))->getFace());
    }
    faces.close();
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

    SceneFaceRayTest test(*scene, preparedScene, faces, ray, hitFlags, exclusions);
    const Ray indexRay = Ray::fromAffine(ray->getOrigin(), ray->getDirection());
    SpatialIndexWorkspace &indexWorkspace = *workspace->getIndexWorkspace();
    SpatialQueryResult result;
    if ( (hitFlags & ANY) != 0 ) {
        result = SceneRayQuery::anyHitInRanges(preparedScene, indexRay, minimumDistance, *maximumDistance, test, indexWorkspace);
    } else {
        result = SceneRayQuery::closestHitInRanges(preparedScene, indexRay, minimumDistance, *maximumDistance, test, indexWorkspace);
    }
    if ( !result.hasHit() ) {
        return NULL;
    }
    test.storeHit(result.getPrimitive(), hitStore);
    *maximumDistance = result.getParameter();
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
        indexWorkspace = new SpatialIndexWorkspace(query.getPreparedScene().getWorkspaceSize());
    }
}

SceneQueryWorkspace::~SceneQueryWorkspace() {
    delete legacyWorkspace;
    legacyWorkspace = NULL;
    delete indexWorkspace;
    indexWorkspace = NULL;
}
