#include <cstring>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/skin/Compound.h"
#include "vsdk/toolkit/skin/MeshSurface.h"
#include "vsdk/toolkit/skin/MeshSurfaceVisitor.h"
#include "vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder.h"

MgfRpkSceneBuilder::MgfRpkSceneBuilder(const double inEpsilon):
    epsilon(inEpsilon),
    materials(nullptr),
    currentMaterial(nullptr),
    vertices(new java::ArrayList<RpkVertex *>()),
    currentPointList(nullptr),
    currentNormalList(nullptr),
    currentVertexList(nullptr),
    currentFaceList(nullptr),
    geometryStackHeadIndex(0),
    geometryStack(),
    currentGeometryList(nullptr),
    allGeometries(new java::ArrayList<RpkGeometry *>()),
    geometries(nullptr)
{
}

MgfRpkSceneBuilder::~MgfRpkSceneBuilder() {
    vertices->dispose();
    delete vertices;
    vertices = nullptr;
    if ( allGeometries != nullptr ) {
        allGeometries->dispose();
        delete allGeometries;
        allGeometries = nullptr;
    }
}

void
MgfRpkSceneBuilder::beginScene() {
    currentGeometryList = new java::ArrayList<RpkGeometry *>();
    if ( materials == nullptr ) {
        materials = new java::ArrayList<PhongMaterial *>();
    }
    geometryStackHeadIndex = 0;
}

int
MgfRpkSceneBuilder::defineMaterial(const MgfMaterialDefinition *definition) {
    const PhongLobe *emission = definition->getEmission();
    const PhongLobe *reflection = definition->getReflection();
    const PhongLobe *transmission = definition->getTransmission();
    if ( emission != nullptr && !emission->getNonDiffuse().isBlack() ) {
        Logger::reportMessage("MgfRpkSceneBuilder", Logger::WARNING, "defineMaterial", "Non-diffuse light sources not yet implemented");
    }
    PhongMaterial *material = new PhongMaterial(
        definition->getName().c_str(),
        reflection != nullptr ? new PhongLobe(*reflection) : nullptr,
        transmission != nullptr ? new PhongLobe(*transmission) : nullptr,
        emission != nullptr ? new PhongLobe(*emission) : nullptr,
        nullptr,
        definition->isSided(),
        definition->getRefractionIndexReal(),
        definition->getRefractionIndexImaginary());
    materials->add(material);
    return static_cast<int>(materials->size() - 1);
}

void
MgfRpkSceneBuilder::selectMaterial(int materialHandle) {
    currentMaterial = materialHandle < 0 ? nullptr : materials->get(materialHandle);
}

Vector3Dd *
MgfRpkSceneBuilder::installPoint(const Vector3Dd &point) {
    Vector3Dd *coord = new Vector3Dd(point.x(), point.y(), point.z());
    currentPointList->add(coord);
    return coord;
}

Vector3Dd *
MgfRpkSceneBuilder::installNormal(double x, double y, double z) {
    Vector3Dd *norm = new Vector3Dd(x, y, z);
    currentNormalList->add(norm);
    return norm;
}

RpkVertex *
MgfRpkSceneBuilder::installVertex(Vector3Dd *point, Vector3Dd *normal) {
    java::ArrayList<Patch *> *newPatchList = new java::ArrayList<Patch *>();
    RpkVertex *vertex = new RpkVertex(point, normal, newPatchList);
    currentVertexList->add(vertex);
    return vertex;
}

int
MgfRpkSceneBuilder::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    Vector3Dd *thePoint = installPoint(point);
    Vector3Dd *theNormal = nullptr;
    if ( normal != nullptr ) {
        theNormal = installNormal(normal->x(), normal->y(), normal->z());
    }
    vertices->add(installVertex(thePoint, theNormal));
    return static_cast<int>(vertices->size() - 1);
}

/**
Creates the vertex at the same position as the given one, with the reversed
normal, for the back faces of two-sided surfaces
*/
void
MgfRpkSceneBuilder::addBackVertex(int vertexHandle) {
    RpkVertex *vertex = vertices->get(vertexHandle);
    if ( vertex->back == nullptr ) {
        Vector3Dd *normal = vertex->normal;
        if ( normal != nullptr ) {
            normal = installNormal(-normal->x(), -normal->y(), -normal->z());
        }
        RpkVertex *back = installVertex(vertex->point, normal);
        vertex->back = back;
        back->back = vertex;
    }
}

RpkVertex *
MgfRpkSceneBuilder::backVertexOf(int vertexHandle) const {
    return vertices->get(vertexHandle)->back;
}

Patch *
MgfRpkSceneBuilder::newFace(RpkVertex *v1, RpkVertex *v2, RpkVertex *v3, RpkVertex *v4, bool reversed) {
    if ( v1 == nullptr || v2 == nullptr || v3 == nullptr ) {
        return nullptr;
    }

    const int numberOfVertices = v4 ? 4 : 3;
    Patch *theFace;
    if ( reversed ) {
        theFace = new Patch(numberOfVertices, v3, v2, v1, v4, epsilon);
    } else {
        theFace = new Patch(numberOfVertices, v1, v2, v3, v4, epsilon);
    }

    currentFaceList->add(theFace);

    return theFace;
}

void
MgfRpkSceneBuilder::addFace(int numberOfVertices, const int *vertexHandles, bool reversed, bool withBackFace) {
    RpkVertex *v4 = numberOfVertices == 4 ? vertices->get(vertexHandles[3]) : nullptr;
    Patch *face = newFace(
        vertices->get(vertexHandles[0]),
        vertices->get(vertexHandles[1]),
        vertices->get(vertexHandles[2]),
        v4,
        reversed);

    if ( withBackFace && face != nullptr ) {
        Patch *twin;
        if ( numberOfVertices == 4 ) {
            twin = newFace(
                backVertexOf(vertexHandles[3]),
                backVertexOf(vertexHandles[2]),
                backVertexOf(vertexHandles[1]),
                backVertexOf(vertexHandles[0]),
                reversed);
        } else {
            twin = newFace(
                backVertexOf(vertexHandles[2]),
                backVertexOf(vertexHandles[1]),
                backVertexOf(vertexHandles[0]),
                nullptr,
                reversed);
        }
        face->setTwin(twin);
        if ( twin != nullptr ) {
            twin->setTwin(face);
        }
    }
}

void
MgfRpkSceneBuilder::beginSurface() {
    // The lists created here go to the MeshSurface of the surface
    currentPointList = new java::ArrayList<Vector3Dd *>();
    currentNormalList = new java::ArrayList<Vector3Dd *>();
    currentVertexList = new java::ArrayList<RpkVertex *>();
    currentFaceList = new java::ArrayList<Patch *>();
}

void
MgfRpkSceneBuilder::disposeCurrentSurfaceLists() {
    if ( currentPointList != nullptr ) {
        for ( int i = 0; i < currentPointList->size(); i++ ) {
            delete currentPointList->get(i);
        }
        currentPointList->dispose();
        delete currentPointList;
        currentPointList = nullptr;
    }
    if ( currentNormalList != nullptr ) {
        for ( int i = 0; i < currentNormalList->size(); i++ ) {
            delete currentNormalList->get(i);
        }
        currentNormalList->dispose();
        delete currentNormalList;
        currentNormalList = nullptr;
    }
    if ( currentVertexList != nullptr ) {
        for ( int i = 0; i < currentVertexList->size(); i++ ) {
            delete currentVertexList->get(i);
        }
        currentVertexList->dispose();
        delete currentVertexList;
        currentVertexList = nullptr;
    }
    if ( currentFaceList != nullptr ) {
        for ( int i = 0; i < currentFaceList->size(); i++ ) {
            delete currentFaceList->get(i);
        }
        currentFaceList->dispose();
        delete currentFaceList;
        currentFaceList = nullptr;
    }
}

bool
MgfRpkSceneBuilder::endSurface(const java::String &objectName) {
    if ( currentGeometryList == nullptr ) {
        currentGeometryList = new java::ArrayList<RpkGeometry *>();
    }

    if ( currentFaceList == nullptr || currentFaceList->size() == 0 ) {
        disposeCurrentSurfaceLists();
        return false;
    }

    // The mesh owns a copy of the object name (null when there is none)
    char *meshObjectName = nullptr;
    if ( !objectName.isEmpty() ) {
        meshObjectName = new char[objectName.length() + 1];
        strcpy(meshObjectName, objectName.c_str());
    }
    MeshSurface *newGeometry = new MeshSurface(
        meshObjectName,
        currentMaterial,
        currentPointList,
        currentNormalList,
        currentVertexList,
        currentFaceList,
        MaterialColorFlags::NO_COLORS,
        epsilon);
    MeshSurfaceVisitor::initializeFacesDefaults(newGeometry);
    currentGeometryList->add(newGeometry);
    allGeometries->add(newGeometry);
    currentPointList = nullptr;
    currentNormalList = nullptr;
    currentVertexList = nullptr;
    currentFaceList = nullptr;
    return true;
}

bool
MgfRpkSceneBuilder::beginObject() {
    if ( geometryStackHeadIndex >= MAXIMUM_GEOMETRY_STACK_DEPTH ) {
        return false;
    }
    geometryStack[geometryStackHeadIndex] = currentGeometryList;
    geometryStackHeadIndex++;
    currentGeometryList = nullptr;
    return true;
}

int
MgfRpkSceneBuilder::endObject() {
    RpkGeometry *newGeometry = nullptr;
    if ( currentGeometryList != nullptr && currentGeometryList->size() > 0 ) {
        newGeometry = new Compound(currentGeometryList, epsilon);
    }

    if ( geometryStackHeadIndex <= 0 ) {
        currentGeometryList = nullptr;
        return OBJECT_STACK_UNDERFLOW;
    }
    geometryStackHeadIndex--;
    currentGeometryList = geometryStack[geometryStackHeadIndex];

    if ( newGeometry != nullptr && currentGeometryList != nullptr ) {
        currentGeometryList->add(newGeometry);
        geometries = currentGeometryList;
        allGeometries->add(newGeometry);
        return OBJECT_CLOSED_WITH_GEOMETRY;
    }
    return OBJECT_CLOSED_EMPTY;
}

void
MgfRpkSceneBuilder::endScene() {
    geometries = currentGeometryList;
}

void
MgfRpkSceneBuilder::removeEmptyMeshSurfaces(java::ArrayList<RpkGeometry *> *geometryList) {
    for ( int i = 0; i < geometryList->size(); i++ ) {
        const RpkGeometry *geometry = geometryList->get(i);
        if ( geometry->className == GeometryClassId::SURFACE_MESH ) {
            const MeshSurface *mesh = static_cast<const MeshSurface *>(geometry);
            if ( mesh->vertices->size() == 0 ) {
                for ( int j = 0; j < allGeometries->size(); j++ ) {
                    const RpkGeometry *deletionCandidate = allGeometries->get(j);
                    if ( deletionCandidate == geometry ) {
                        allGeometries->remove(j);
                        break;
                    }
                }
                delete geometry;
                geometryList->remove(i);
                i--;
            }
        }
    }
}

void
MgfRpkSceneBuilder::freeModel() {
    if ( currentGeometryList != nullptr ) {
        java::System::out.printf("Freeing %ld geometries\n", currentGeometryList->size());
        long surfaces = 0;
        long patchSets = 0;
        long compounds = 0;
        long compoundChildren = 0;
        long innerCompoundChildren = 0;
        long unknowns = 0;
        for ( int i = 0; i < currentGeometryList->size(); i++ ) {
            const RpkGeometry *geometry = currentGeometryList->get(i);
            if ( geometry->className == GeometryClassId::SURFACE_MESH ) {
                surfaces++;
            } else if ( geometry->className == GeometryClassId::PATCH_SET ) {
                patchSets++;
            } else if ( geometry->className == GeometryClassId::COMPOUND ) {
                const Compound *compound = dynamic_cast<const Compound *>(geometry);
                if ( compound->children != nullptr ) {
                    compoundChildren += compound->children->size();
                }
                compounds++;
            } else {
                unknowns++;
            }
        }
        java::System::out.printf("  - MeshSurfaces: %ld\n", surfaces);
        java::System::out.printf("  - Patch sets: %ld\n", patchSets);
        java::System::out.printf("  - Compounds: %ld\n", compounds);
        java::System::out.printf("    . Children: %ld\n", compoundChildren);
        java::System::out.printf("    . Inner children: %ld\n", innerCompoundChildren);
        java::System::out.printf("  - Unknowns: %ld\n", unknowns);
        java::System::out.flush();
    }

    if ( allGeometries != nullptr ) {
        for ( int i = 0; i < allGeometries->size(); i++ ) {
            delete allGeometries->get(i);
        }
        allGeometries->dispose();
    }

    if ( currentGeometryList != nullptr ) {
        currentGeometryList->dispose();
        delete currentGeometryList;
        currentGeometryList = nullptr;
        geometries = nullptr;
    }

    if ( materials != nullptr ) {
        for ( int i = 0; i < materials->size(); i++ ) {
            delete materials->get(i);
        }
        materials->dispose();
        delete materials;
        materials = nullptr;
    }
    currentMaterial = nullptr;
}
