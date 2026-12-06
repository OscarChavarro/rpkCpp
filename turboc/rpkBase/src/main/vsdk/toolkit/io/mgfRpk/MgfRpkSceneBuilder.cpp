#include <string.h>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/skin/Compound.h"
#include "vsdk/toolkit/skin/MeshSurface.h"
#include "vsdk/toolkit/numericalAnalysis/MeshSurfaceVisitor.h"
#include "vsdk/toolkit/material/PhongEmittanceDistributionFunction.h"
#include "vsdk/toolkit/material/PhongBidirectionalScatteringDistributionFunction.h"
#include "vsdk/toolkit/material/PhongBidirectionalReflectanceDistributionFunction.h"
#include "vsdk/toolkit/material/PhongBidirectionalTransmittanceDistributionFunction.h"
#include "vsdk/toolkit/io/mgfRpk/MgfRpkSceneBuilder.h"

MgfRpkSceneBuilder::MgfRpkSceneBuilder(RpkMaterial *inInitialMaterial, double inEpsilon):
    initialMaterial(inInitialMaterial),
    epsilon(inEpsilon),
    materials(NULL),
    currentMaterial(inInitialMaterial),
    vertices(new ArrayList<RpkVertex *>()),
    currentPointList(NULL),
    currentNormalList(NULL),
    currentVertexList(NULL),
    currentFaceList(NULL),
    geometryStackHeadIndex(0),
    geometryStack(),
    currentGeometryList(NULL),
    allGeometries(new ArrayList<RpkGeometry *>()),
    geometries(NULL)
{
}

MgfRpkSceneBuilder::~MgfRpkSceneBuilder() {
    vertices->dispose();
    delete vertices;
    vertices = NULL;
    if ( allGeometries != NULL ) {
        allGeometries->dispose();
        delete allGeometries;
        allGeometries = NULL;
    }
}

void
MgfRpkSceneBuilder::beginScene() {
    currentGeometryList = new ArrayList<RpkGeometry *>();
    if ( materials == NULL ) {
        materials = new ArrayList<RpkMaterial *>();
    }
    geometryStackHeadIndex = 0;
}

int
MgfRpkSceneBuilder::defineMaterial(const MgfMaterialDefinition *definition) {
    const MgfMaterialLobe *emission = definition->getEmission();
    const MgfMaterialLobe *reflection = definition->getReflection();
    const MgfMaterialLobe *transmission = definition->getTransmission();

    PhongEmitDistFunc *edf = NULL;
    if ( emission != NULL ) {
        edf = new PhongEmitDistFunc(emission->getDiffuse(), emission->getSpecular(), emission->getExponent());
    }

    PhongBidirReflDistFunc *brdf = NULL;
    if ( reflection != NULL ) {
        brdf = new PhongBidirReflDistFunc(reflection->getDiffuse(), reflection->getSpecular(), reflection->getExponent());
    }

    PhongBidirTransDistFunc *btdf = NULL;
    if ( transmission != NULL ) {
        btdf = new PhongBidirTransDistFunc(
            transmission->getDiffuse(),
            transmission->getSpecular(),
            transmission->getExponent(),
            definition->getRefractionIndexReal(),
            definition->getRefractionIndexImaginary());
    }

    PhongBidirScattDistFunc *bsdf = new PhongBidirScattDistFunc(brdf, btdf, NULL);
    RpkMaterial *material = new RpkMaterial(
        definition->getName().c_str(),
        edf,
        bsdf,
        definition->isSided());
    materials->add(material);
    return (int)(materials->size() - 1);
}

void
MgfRpkSceneBuilder::selectMaterial(int materialHandle) {
    currentMaterial = materialHandle < 0 ? initialMaterial : materials->get(materialHandle);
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
    ArrayList<Patch *> *newPatchList = new ArrayList<Patch *>();
    RpkVertex *vertex = new RpkVertex(point, normal, NULL, newPatchList);
    currentVertexList->add(vertex);
    return vertex;
}

int
MgfRpkSceneBuilder::addVertex(const Vector3Dd &point, const Vector3Dd *normal) {
    Vector3Dd *thePoint = installPoint(point);
    Vector3Dd *theNormal = NULL;
    if ( normal != NULL ) {
        theNormal = installNormal(normal->x(), normal->y(), normal->z());
    }
    vertices->add(installVertex(thePoint, theNormal));
    return (int)(vertices->size() - 1);
}

/**
Creates the vertex at the same position as the given one, with the reversed
normal, for the back faces of two-sided surfaces
*/
void
MgfRpkSceneBuilder::addBackVertex(int vertexHandle) {
    RpkVertex *vertex = vertices->get(vertexHandle);
    if ( vertex->back == NULL ) {
        Vector3Dd *normal = vertex->normal;
        if ( normal != NULL ) {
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
    if ( v1 == NULL || v2 == NULL || v3 == NULL ) {
        return NULL;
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
    RpkVertex *v4 = numberOfVertices == 4 ? vertices->get(vertexHandles[3]) : NULL;
    Patch *face = newFace(
        vertices->get(vertexHandles[0]),
        vertices->get(vertexHandles[1]),
        vertices->get(vertexHandles[2]),
        v4,
        reversed);

    if ( withBackFace && face != NULL ) {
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
                NULL,
                reversed);
        }
        face->twin = twin;
        if ( twin != NULL ) {
            twin->twin = face;
        }
    }
}

void
MgfRpkSceneBuilder::beginSurface() {
    // The lists created here go to the MeshSurface of the surface
    currentPointList = new ArrayList<Vector3Dd *>();
    currentNormalList = new ArrayList<Vector3Dd *>();
    currentVertexList = new ArrayList<RpkVertex *>();
    currentFaceList = new ArrayList<Patch *>();
}

void
MgfRpkSceneBuilder::disposeCurrentSurfaceLists() {
    if ( currentPointList != NULL ) {
        for ( int i = 0; i < currentPointList->size(); i++ ) {
            delete currentPointList->get(i);
        }
        currentPointList->dispose();
        delete currentPointList;
        currentPointList = NULL;
    }
    if ( currentNormalList != NULL ) {
        for ( int i = 0; i < currentNormalList->size(); i++ ) {
            delete currentNormalList->get(i);
        }
        currentNormalList->dispose();
        delete currentNormalList;
        currentNormalList = NULL;
    }
    if ( currentVertexList != NULL ) {
        for ( int i = 0; i < currentVertexList->size(); i++ ) {
            delete currentVertexList->get(i);
        }
        currentVertexList->dispose();
        delete currentVertexList;
        currentVertexList = NULL;
    }
    if ( currentFaceList != NULL ) {
        for ( int i = 0; i < currentFaceList->size(); i++ ) {
            delete currentFaceList->get(i);
        }
        currentFaceList->dispose();
        delete currentFaceList;
        currentFaceList = NULL;
    }
}

bool
MgfRpkSceneBuilder::endSurface(const String &objectName) {
    if ( currentGeometryList == NULL ) {
        currentGeometryList = new ArrayList<RpkGeometry *>();
    }

    if ( currentFaceList == NULL || currentFaceList->size() == 0 ) {
        disposeCurrentSurfaceLists();
        return false;
    }

    // The mesh owns a copy of the object name (null when there is none)
    char *meshObjectName = NULL;
    if ( !objectName.isEmpty() ) {
        meshObjectName = new char[objectName.length() + 1];
        strcpy(meshObjectName, objectName.c_str());
    }
    MeshSurface *newGeometry = new MeshSurface(
        meshObjectName,
        currentMaterial,
        currentPointList,
        currentNormalList,
        NULL, // null texture coordinate list
        currentVertexList,
        currentFaceList,
        NO_COLORS,
        epsilon);
    MeshSurfaceVisitor::initializeFacesDefaults(newGeometry);
    currentGeometryList->add(newGeometry);
    allGeometries->add(newGeometry);
    currentPointList = NULL;
    currentNormalList = NULL;
    currentVertexList = NULL;
    currentFaceList = NULL;
    return true;
}

bool
MgfRpkSceneBuilder::beginObject() {
    if ( geometryStackHeadIndex >= MAXIMUM_GEOMETRY_STACK_DEPTH ) {
        return false;
    }
    geometryStack[geometryStackHeadIndex] = currentGeometryList;
    geometryStackHeadIndex++;
    currentGeometryList = NULL;
    return true;
}

int
MgfRpkSceneBuilder::endObject() {
    RpkGeometry *newGeometry = NULL;
    if ( currentGeometryList != NULL && currentGeometryList->size() > 0 ) {
        newGeometry = new Compound(currentGeometryList, epsilon);
    }

    if ( geometryStackHeadIndex <= 0 ) {
        currentGeometryList = NULL;
        return OBJECT_STACK_UNDERFLOW;
    }
    geometryStackHeadIndex--;
    currentGeometryList = geometryStack[geometryStackHeadIndex];

    if ( newGeometry != NULL && currentGeometryList != NULL ) {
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
MgfRpkSceneBuilder::removeEmptyMeshSurfaces(ArrayList<RpkGeometry *> *geometryList) {
    for ( int i = 0; i < geometryList->size(); i++ ) {
        const RpkGeometry *geometry = geometryList->get(i);
        if ( geometry->className == SURFACE_MESH ) {
            const MeshSurface *mesh = ((const MeshSurface *)(geometry));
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
    if ( currentGeometryList != NULL ) {
        System::out.printf("Freeing %ld geometries\n", currentGeometryList->size());
        long surfaces = 0;
        long patchSets = 0;
        long compounds = 0;
        long compoundChildren = 0;
        long innerCompoundChildren = 0;
        long unknowns = 0;
        for ( int i = 0; i < currentGeometryList->size(); i++ ) {
            const RpkGeometry *geometry = currentGeometryList->get(i);
            if ( geometry->className == SURFACE_MESH ) {
                surfaces++;
            } else if ( geometry->className == PATCH_SET ) {
                patchSets++;
            } else if ( geometry->className == COMPOUND ) {
                const Compound *compound = ((const Compound *)(geometry));
                if ( compound->children != NULL ) {
                    compoundChildren += compound->children->size();
                }
                compounds++;
            } else {
                unknowns++;
            }
        }
        System::out.printf("  - MeshSurfaces: %ld\n", surfaces);
        System::out.printf("  - Patch sets: %ld\n", patchSets);
        System::out.printf("  - Compounds: %ld\n", compounds);
        System::out.printf("    . Children: %ld\n", compoundChildren);
        System::out.printf("    . Inner children: %ld\n", innerCompoundChildren);
        System::out.printf("  - Unknowns: %ld\n", unknowns);
        System::out.flush();
    }

    if ( allGeometries != NULL ) {
        for ( int i = 0; i < allGeometries->size(); i++ ) {
            delete allGeometries->get(i);
        }
        allGeometries->dispose();
    }

    if ( currentGeometryList != NULL ) {
        currentGeometryList->dispose();
        delete currentGeometryList;
        currentGeometryList = NULL;
        geometries = NULL;
    }

    if ( materials != NULL ) {
        for ( int i = 0; i < materials->size(); i++ ) {
            delete materials->get(i);
        }
        materials->dispose();
        delete materials;
        materials = NULL;
    }
    currentMaterial = initialMaterial;
}
