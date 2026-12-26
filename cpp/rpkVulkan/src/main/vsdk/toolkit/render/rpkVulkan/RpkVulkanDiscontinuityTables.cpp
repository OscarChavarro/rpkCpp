#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanDiscontinuityTables.h"

RpkVulkanDiscontinuityTables::RpkVulkanDiscontinuityTables():
    numbers(), integers(), numberOfElements(0), numberOfTriangles(0)
{
}

void
RpkVulkanDiscontinuityTables::addVector(const Vector3Dd &vector) {
    numbers.add(vector.x());
    numbers.add(vector.y());
    numbers.add(vector.z());
}

void
RpkVulkanDiscontinuityTables::addColor(const ColorRgb &color) {
    numbers.add(color.getR());
    numbers.add(color.getG());
    numbers.add(color.getB());
}

/**
Appends the record of an element and those below it
@return the first integer of its record
*/
int
RpkVulkanDiscontinuityTables::addElement(const TriangleElement *elementRef) {
    numberOfElements++;
    const int record = (int)integers.size();
    const int children = elementRef->isLeaf() ? 0 : elementRef->getNumberOfChildren();
    integers.add(children);
    integers.add((int32_t)numbers.size());
    for ( int i = 0; i < 3; i++ ) {
        numbers.add(elementRef->getPlaneVertex(i).x());
        numbers.add(elementRef->getPlaneVertex(i).y());
    }
    addColor(elementRef->getRadiance());
    for ( int i = 0; i < children; i++ ) {
        integers.add(0);
    }
    for ( int i = 0; i < children; i++ ) {
        const int child = addElement(elementRef->getChild(i));
        integers.set(record + ELEMENT_RECORD_INTEGERS + i, child);
    }
    return record;
}

/**
Appends the record of a local mesh
@return the first integer of its record
*/
int
RpkVulkanDiscontinuityTables::addLocalMesh(const LocalMesh &localMesh) {
    const int record = (int)integers.size();
    const int triangles = localMesh.getNumberOfTriangles();
    numberOfTriangles += triangles;
    integers.add(triangles);
    if ( triangles == 0 ) {
        for ( int i = 1; i < LOCAL_MESH_INTEGERS; i++ ) {
            integers.add(0);
        }
        return record;
    }
    const int columns = localMesh.getColumns();
    const int rows = localMesh.getRows();
    const int cells = rows * columns;
    integers.add(columns);
    integers.add(rows);
    integers.add((int32_t)numbers.size());
    numbers.add(localMesh.getMinimumX());
    numbers.add(localMesh.getMinimumY());
    numbers.add(localMesh.getCellWidth());
    numbers.add(localMesh.getCellHeight());
    integers.add((int32_t)numbers.size());
    for ( int t = 0; t < triangles; t++ ) {
        /// BORROW: result of `getTriangle`; valid in this function; never deleted here.
        const QuadraticTriangle *triangleRef = localMesh.getTriangle(t);
        for ( int k = 0; k < 3; k++ ) {
            numbers.add(triangleRef->getVertex(k).x());
            numbers.add(triangleRef->getVertex(k).y());
        }
        numbers.add(triangleRef->getDoubleArea());
        for ( int k = 0; k < QUADRATIC_TRIANGLE_NODES; k++ ) {
            addColor(triangleRef->getNode(k));
        }
    }
    integers.add((int32_t)(integers.size() + 1 + cells + 1));
    for ( int c = 0; c <= cells; c++ ) {
        integers.add(localMesh.getCellStart(c));
    }
    for ( int i = 0; i < localMesh.getCellStart(cells); i++ ) {
        integers.add(localMesh.getCellTriangle(i));
    }
    return record;
}

/**
Appends the record of the mesh of a face
@return the first integer of its record
*/
int
RpkVulkanDiscontinuityTables::addFace(const Patch &patch, const PatchMesh &mesh, const bool smoothShading) {
    const int record = (int)integers.size();
    const int roots = mesh.getNumberOfRoots();
    integers.add((int32_t)numbers.size());
    integers.add(roots);
    integers.add(-1);
    const PlanarFace &face = patch.getFace();
    for ( int i = 0; i < FACE_VERTICES; i++ ) {
        addVector(i < face.getNumberOfVertices() ? face.getPosition(i) : Vector3Dd(0.0, 0.0, 0.0));
    }
    addVector(mesh.getFrame().getOrigin());
    addVector(mesh.getFrame().getXAxis());
    addVector(mesh.getFrame().getYAxis());
    numbers.add(mesh.getFace().getTolerance());
    for ( int i = 0; i < roots; i++ ) {
        integers.add(0);
    }
    for ( int i = 0; i < roots; i++ ) {
        const int root = addElement(mesh.getRoot(i));
        integers.set(record + FACE_RECORD_INTEGERS + i, root);
    }
    if ( smoothShading && mesh.getLocalMesh() != nullptr ) {
        const int local = addLocalMesh(*mesh.getLocalMesh());
        integers.set(record + 2, local);
    }
    return record;
}

void
RpkVulkanDiscontinuityTables::build(
    const Scene &scene,
    const DiscontinuityMeshingRadianceMethod &radianceMethod,
    const bool smoothShading)
{
    numbers.clear();
    integers.clear();
    numberOfElements = 0;
    numberOfTriangles = 0;
    if ( smoothShading ) {
        radianceMethod.ensureLocalPass();
    }
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    const int numberOfFaces = preparedScene.getNumberOfPrimitives();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        integers.add(-1);
    }
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const Patch *patch = scene.getFace(preparedScene.getPrimitiveAt(i));
        /// BORROW: result of `getPatchMesh`; valid in this function; never deleted here.
        const PatchMesh *meshRef = radianceMethod.getPatchMesh(patch->getFaceIndex());
        if ( meshRef != nullptr ) {
            const int record = addFace(*patch, *meshRef, smoothShading);
            integers.set(i, record);
        }
    }
}

int
RpkVulkanDiscontinuityTables::getRadianceMethod() const {
    return DISCONTINUITY_MESHING;
}

const java::ArrayList<double> &
RpkVulkanDiscontinuityTables::getNumbers() const {
    return numbers;
}

const java::ArrayList<int32_t> &
RpkVulkanDiscontinuityTables::getIntegers() const {
    return integers;
}

java::String
RpkVulkanDiscontinuityTables::describe() const {
    return java::String::format("%d discontinuity meshing elements, %d local mesh triangles", numberOfElements,
        numberOfTriangles);
}
