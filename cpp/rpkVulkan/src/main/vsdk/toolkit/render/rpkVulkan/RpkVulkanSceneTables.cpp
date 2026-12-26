#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanSceneTables.h"

RpkVulkanSceneTables::RpkVulkanSceneTables(): tables(), faceBounds(), numberOfFaces(0), problem()
{
}

/**
The numbers of CameraRaySampler::generateDirection: the device repeats its
operations
*/
void
RpkVulkanSceneTables::addCamera(const Camera &camera, const double epsilon) {
    tables.addVector(camera.getPosition());
    tables.addVector(camera.getFront());
    tables.addVector(camera.getRightWithScale());
    tables.addVector(camera.getUpWithScale());
    tables.addNumber(camera.getFrontWithScale().length());
    tables.addNumber(camera.getViewportXSize());
    tables.addNumber(camera.getViewportYSize());
    tables.addNumber(epsilon);
}

/**
As PlanarFaceTable::addFace
*/
void
RpkVulkanSceneTables::addFace(const PlanarFace &face) {
    tables.addVector(face.getNormal());
    tables.addNumber(face.getPlaneConstant());
    const int numberOfVertices = face.getNumberOfVertices();
    for ( int i = 0; i < FACE_VERTICES; i++ ) {
        double a = 0.0;
        double b = 0.0;
        if ( i < numberOfVertices ) {
            face.projectedPosition(i, &a, &b);
        }
        tables.addNumber(a);
        tables.addNumber(b);
    }
    tables.addInteger((numberOfVertices == 3 ? TRIANGLE_YZ : QUADRILATERAL_YZ) + face.getDominantAxis());
}

bool
RpkVulkanSceneTables::addFaces(const Scene &scene) {
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    if ( preparedScene.getIndexMethod() != SceneIndexMethod::WALD2007_BINNED_SAH ) {
        problem = "the device needs the wald2007 acceleration method";
        return false;
    }
    if ( preparedScene.getUnboundedPrimitives().size() > 0 ) {
        problem = "the scene has faces without bounds";
        return false;
    }
    const BinnedSahHierarchy &hierarchy =
        static_cast<const BinnedSahSpatialIndex *>(preparedScene.getIndex())->getHierarchy();
    numberOfFaces = preparedScene.getNumberOfPrimitives();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const int primitive = preparedScene.getPrimitiveAt(i);
        addFace(scene.getFace(primitive)->getFace());
        const double *bounds = preparedScene.getBounds(primitive);
        for ( int k = 0; k < 6; k++ ) {
            faceBounds.add(bounds[k]);
        }
    }
    // The first entry of a leaf is its first face in the table
    tables.addHierarchy(hierarchy, 0);
    return true;
}

bool
RpkVulkanSceneTables::build(const Scene &scene, const double epsilon) {
    tables.clear();
    faceBounds.clear();
    numberOfFaces = 0;
    problem = "";
    addCamera(*scene.camera, epsilon);
    if ( tables.getNumbers().size() != CAMERA_NUMBERS ) {
        problem = "the camera block does not match sceneTables.glsl";
        return false;
    }
    if ( !addFaces(scene) ) {
        return false;
    }
    if ( tables.getNumbers().size() != CAMERA_NUMBERS + (long int)FACE_STRIDE * numberOfFaces ) {
        problem = "the face rows do not match sceneTables.glsl";
        return false;
    }
    return true;
}

const VulkanGeometryTables &
RpkVulkanSceneTables::getTables() const {
    return tables;
}

const java::ArrayList<double> &
RpkVulkanSceneTables::getFaceBounds() const {
    return faceBounds;
}

int
RpkVulkanSceneTables::getNumberOfFaces() const {
    return numberOfFaces;
}

const java::String &
RpkVulkanSceneTables::getProblem() const {
    return problem;
}
