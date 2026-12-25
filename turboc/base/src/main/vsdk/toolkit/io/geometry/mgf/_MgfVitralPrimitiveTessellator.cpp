#include <stdlib.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfBoundaryFaceEmitter.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfSurfaceNormalModel.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTessellationMath.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexFaceEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVitralPrimitiveTessellator.h"

// C++ port note: defined here (no static member initializers in Turbo C++ 3.0)
const char *const _MgfVitralPrimitiveTessellator::LIGHT_MATERIAL_SUFFIX = " (tessellated light)";

BOOLEAN
_MgfVitralPrimitiveTessellator::currentMaterialEmits(const _MgfReaderState *stateRef) {
    return stateRef->getMaterials().getCurrentMaterialContext()->getMaterial().getDiffuseEmission().getValue() > 0.0;
}

/**
Divisions of a circle of the primitive being read: those of the lights or
of the reflectors, by its material
*/
int
_MgfVitralPrimitiveTessellator::circleDivisions(const _MgfReaderState *stateRef) {
    const MgfReaderConfiguration &configuration = stateRef->getConfiguration();
    const int quarter = currentMaterialEmits(stateRef)
        ? configuration.getLightQuarterCircleDivs()
        : configuration.getReflectorQuarterCircleDivs();
    return 4 * Math::max(1, quarter);
}

/**
Divisions of a circle of the tessellation whose area a light keeps: those
of the reflectors when the primitive being read is a light with other
divisions, otherwise 0 (nothing to keep)
*/
int
_MgfVitralPrimitiveTessellator::referenceDivisions(const _MgfReaderState *stateRef) {
    const int reflectors = 4 * Math::max(1, stateRef->getConfiguration().getReflectorQuarterCircleDivs());
    if ( !currentMaterialEmits(stateRef) || circleDivisions(stateRef) == reflectors ) {
        return 0;
    }
    return reflectors;
}

/**
Emits the faces of `solidRef`. A light with a `referenceRef` (the primitive with
the reflectors' divisions) emits them with a material of its own, whose
emittance keeps the power of the reference. The surface of the primitive is
open and its material is taken now (the scene builder takes the selected
material when the surface ends); afterwards the current material context is
as written, marked as changed, so that the next surface defines it again
*/
int
_MgfVitralPrimitiveTessellator::emitPrimitive(
    const _MgfBoundaryFaceEmitter &emitter,
    PolyhedralBoundedSolid *solidRef,
    PolyhedralBoundedSolid *referenceRef,
    const _MgfSurfaceNormalModel &model,
    _MgfReaderState *stateRef,
    double epsilon)
{
    const double area = referenceRef == NULL ? 0.0 : _MgfBoundaryFaceEmitter::emittedArea(solidRef, model, epsilon);
    if ( area <= 0.0 ) {
        return emitter.emitSolid(solidRef, model, stateRef, epsilon);
    }
    const double factor = _MgfBoundaryFaceEmitter::emittedArea(referenceRef, model, epsilon) / area;

    /// BORROW: result of `_MgfMaterialRegistry::getCurrentMaterialContext`; valid in this function;
    /// never deleted here.
    _MgfMaterialContext *contextRef = stateRef->getMaterials().getCurrentMaterialContext();
    _MgfMaterialSelection &selection = stateRef->getMaterialSelection();
    const String name = selection.getCurrentMaterialName();
    const MgfMaterialComponent emittance = contextRef->getMaterial().getDiffuseEmission();

    // Another name: a later lookup of the material by its name never finds
    // the scaled one
    contextRef->getMaterial().setDiffuseEmission(
        MgfMaterialComponent(emittance.getValue() * factor, emittance.getColor(), emittance.getRoughness()));
    contextRef->markChanged();
    // C++ port note: no conditional expression over String temporaries
    String lightName("unnamed");
    if ( !name.isEmpty() ) {
        lightName = name;
    }
    selection.setCurrentMaterialName(lightName + LIGHT_MATERIAL_SUFFIX);
    _MgfMaterialEntitySupport::mgfGetCurrentMaterial(stateRef->getConfiguration().isSingleSided(), stateRef);
    const int errorCode = emitter.emitSolid(solidRef, model, stateRef, epsilon);

    contextRef->getMaterial().setDiffuseEmission(emittance);
    contextRef->markChanged();
    selection.setCurrentMaterialName(name);
    return errorCode;
}

/**
sph center radius
*/
int
_MgfVitralPrimitiveTessellator::handleSphere(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    if ( argumentCount != 3 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    const _MgfVertexContext *centerRef = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), stateRef);
    if ( centerRef == NULL ) {
        return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( !_MgfTokenValidator::isFloat(argumentValues.get(2)) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    double radius = strtod(argumentValues.get(2).c_str(), NULL);
    if ( Math::abs(radius) <= VSDK::EPSILON ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    // As the classic tessellation, the axis of the sphere is +Z
    Vector3Dd u;
    Vector3Dd v;
    Vector3Dd w(0.0, 0.0, 1.0);
    _MgfTessellationMath::mgfMakeAxes(&u, &v, &w, VSDK::EPSILON);

    int n = circleDivisions(stateRef);
    int r = referenceDivisions(stateRef);
    Sphere sphere(Math::abs(radius));
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid *solid = sphere.exportToPolyhedralBoundedSolid(n, n / 2);
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid *reference = r > 0 ? sphere.exportToPolyhedralBoundedSolid(r, r / 2) : (PolyhedralBoundedSolid *)NULL;
    _MgfBoundaryFaceEmitter emitter(centerRef->getPoint(), u, v, w, radius < 0.0);
    int errorCode = emitPrimitive(emitter, solid, reference, _MgfSurfaceNormalModel::sphere(), stateRef, VSDK::EPSILON);
    delete solid;
    delete reference;
    return errorCode;
}

/**
cyl bottomCenter radius topCenter: a cone with equal radii
*/
int
_MgfVitralPrimitiveTessellator::handleCylinder(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    if ( argumentCount != 4 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    ArrayList<String> coneArguments;
    coneArguments.ensureCapacity(5);
    coneArguments.add(_MgfEntity::name(_MgfEntity::CONE));
    coneArguments.add(argumentValues.get(1));
    coneArguments.add(argumentValues.get(2));
    coneArguments.add(argumentValues.get(3));
    coneArguments.add(argumentValues.get(2));
    return handleCone(coneArguments, stateRef);
}

/**
cone center1 radius1 center2 radius2: the open lateral surface of a cone.
Radii of opposite signs are illegal, one radius may be 0 (the apex) and
negative radii turn the surface inwards
*/
int
_MgfVitralPrimitiveTessellator::handleCone(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    if ( argumentCount != 5 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    const _MgfVertexContext *v1ContextRef = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), stateRef);
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    const _MgfVertexContext *v2ContextRef = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(3), stateRef);
    if ( v1ContextRef == NULL || v2ContextRef == NULL ) {
        return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( !_MgfTokenValidator::isFloat(argumentValues.get(2)) || !_MgfTokenValidator::isFloat(argumentValues.get(4)) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    double radius1 = strtod(argumentValues.get(2).c_str(), NULL);
    _MgfTessellationMath::roundDeltaToZero(radius1, VSDK::EPSILON);
    double radius2 = strtod(argumentValues.get(4).c_str(), NULL);
    _MgfTessellationMath::roundDeltaToZero(radius2, VSDK::EPSILON);

    if ( radius1 == 0.0 && radius2 == 0.0 ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    if ( radius1 != 0.0 && radius2 != 0.0 && ((radius1 < 0.0) != (radius2 < 0.0)) ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    // The base of the VITRAL cone is the end with the non zero radius,
    // the classic tessellation took the end 2 when it could
    if ( radius2 == 0.0 ) {
        return emitCone(v1ContextRef->getPoint(), radius1, v2ContextRef->getPoint(), radius2, stateRef, VSDK::EPSILON);
    }
    return emitCone(v2ContextRef->getPoint(), radius2, v1ContextRef->getPoint(), radius1, stateRef, VSDK::EPSILON);
}

int
_MgfVitralPrimitiveTessellator::emitCone(
    const Vector3Dd &bottomCenter,
    double bottomRadius,
    const Vector3Dd &topCenter,
    double topRadius,
    _MgfReaderState *stateRef,
    double epsilon)
{
    Vector3Dd w(topCenter.x() - bottomCenter.x(), topCenter.y() - bottomCenter.y(), topCenter.z() - bottomCenter.z());
    double height = _MgfTessellationMath::normalizeAndGivePreviousNorm(&w, epsilon);
    if ( _MgfTessellationMath::doubleEqual(height, 0.0, epsilon) ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    Vector3Dd u;
    Vector3Dd v;
    _MgfTessellationMath::mgfMakeAxes(&u, &v, &w, epsilon);

    BOOLEAN inwards = bottomRadius < 0.0;
    double bottom = Math::abs(bottomRadius);
    double top = Math::abs(topRadius);
    int r = referenceDivisions(stateRef);
    Cone cone(bottom, top, height);
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(circleDivisions(stateRef), 1, FALSE);
    /// OWN: deleted in this function.
    PolyhedralBoundedSolid *reference = r > 0 ? cone.exportToPolyhedralBoundedSolid(r, 1, FALSE) : (PolyhedralBoundedSolid *)NULL;
    _MgfBoundaryFaceEmitter emitter(bottomCenter, u, v, w, inwards);
    int errorCode = emitPrimitive(emitter, solid, reference, _MgfSurfaceNormalModel::coneLamina(bottom, top, height), stateRef, epsilon);
    delete solid;
    delete reference;
    return errorCode;
}

/**
torus center minorRadius maxRadius: the center vertex gives the axis as its
normal. The distance from the axis goes from the first radius to the second
one; both negative turn the surface inwards
*/
int
_MgfVitralPrimitiveTessellator::handleTorus(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    if ( argumentCount != 4 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    const _MgfVertexContext *centerRef = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), stateRef);
    if ( centerRef == NULL ) {
        return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( _MgfTessellationMath::isNull(centerRef->getNormal(), VSDK::EPSILON) ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    if ( !_MgfTokenValidator::isFloat(argumentValues.get(2)) || !_MgfTokenValidator::isFloat(argumentValues.get(3)) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    double minRadius = strtod(argumentValues.get(2).c_str(), NULL);
    _MgfTessellationMath::roundDeltaToZero(minRadius, VSDK::EPSILON);
    double maxRadius = strtod(argumentValues.get(3).c_str(), NULL);
    if ( minRadius == 0.0 || (minRadius > 0.0 ? maxRadius - minRadius : minRadius - maxRadius) <= 0.0 ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    Vector3Dd u;
    Vector3Dd v;
    _MgfTessellationMath::mgfMakeAxes(&u, &v, &centerRef->getNormal(), VSDK::EPSILON);

    double majorRadius = Math::abs(0.5 * (minRadius + maxRadius));
    double tubeRadius = Math::abs(0.5 * (maxRadius - minRadius));
    int n = circleDivisions(stateRef);
    int r = referenceDivisions(stateRef);
    Torus torus(majorRadius, tubeRadius);
    /// OWN: new solid; deleted at the end of this function.
    PolyhedralBoundedSolid *solid = torus.exportToPolyhedralBoundedSolid(n, n);
    /// OWN: new solid, or null without reference divisions; deleted at the end of this function.
    PolyhedralBoundedSolid *reference = r > 0 ? torus.exportToPolyhedralBoundedSolid(r, r) : (PolyhedralBoundedSolid *)NULL;
    _MgfBoundaryFaceEmitter emitter(centerRef->getPoint(), u, v, centerRef->getNormal(), minRadius < 0.0);
    int errorCode = emitPrimitive(emitter, solid, reference, _MgfSurfaceNormalModel::torus(majorRadius), stateRef, VSDK::EPSILON);
    delete solid;
    delete reference;
    return errorCode;
}

/**
ring center innerRadius outerRadius: a planar disk (inner radius 0) or
annulus facing the normal of the center vertex
*/
int
_MgfVitralPrimitiveTessellator::handleRing(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    if ( argumentCount != 4 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    const _MgfVertexContext *centerRef = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), stateRef);
    if ( centerRef == NULL ) {
        return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( _MgfTessellationMath::isNull(centerRef->getNormal(), VSDK::EPSILON) ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    if ( !_MgfTokenValidator::isFloat(argumentValues.get(2)) || !_MgfTokenValidator::isFloat(argumentValues.get(3)) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    double minRadius = strtod(argumentValues.get(2).c_str(), NULL);
    _MgfTessellationMath::roundDeltaToZero(minRadius, VSDK::EPSILON);
    double maxRadius = strtod(argumentValues.get(3).c_str(), NULL);
    if ( minRadius < 0.0 || maxRadius <= minRadius ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    Vector3Dd u;
    Vector3Dd v;
    _MgfTessellationMath::mgfMakeAxes(&u, &v, &centerRef->getNormal(), VSDK::EPSILON);

    double innerRadius = _MgfTessellationMath::doubleEqual(minRadius, 0.0, VSDK::EPSILON) ? 0.0 : minRadius;
    int r = referenceDivisions(stateRef);
    /// OWN: new solid; deleted at the end of this function.
    PolyhedralBoundedSolid *solid = Tube::createWasherLamina(innerRadius, maxRadius, 0.0, circleDivisions(stateRef), TRUE);
    /// OWN: new solid, or null without reference divisions; deleted at the end of this function.
    PolyhedralBoundedSolid *reference = r > 0 ? Tube::createWasherLamina(innerRadius, maxRadius, 0.0, r, TRUE) : (PolyhedralBoundedSolid *)NULL;
    _MgfBoundaryFaceEmitter emitter(centerRef->getPoint(), u, v, centerRef->getNormal(), FALSE);
    int errorCode = emitPrimitive(emitter, solid, reference, _MgfSurfaceNormalModel::flatLamina(), stateRef, VSDK::EPSILON);
    delete solid;
    delete reference;
    return errorCode;
}

/**
prism v1 v2 ... vn length: the polygon v1 .. vn (counterclockwise around its
normal) extruded `length` units against its normal; a negative length
extrudes it along the normal, with the surface facing inwards. The walls
take the normals of the vertices of the polygon, if any of them has one
*/
int
_MgfVitralPrimitiveTessellator::handlePrism(const ArrayList<String> &argumentValues, _MgfReaderState *stateRef) {
    const int argumentCount = (int)(argumentValues.size());
    const int maximumVertices = _MgfBoundaryFaceEmitter::MAXIMUM_FACE_VERTICES;
    /// ARENA: elements are named vertices of the vertex registry, which deletes them.
    const _MgfVertexContext *polygonRef[_MgfBoundaryFaceEmitter::MAXIMUM_FACE_VERTICES];

    if ( argumentCount < 5 || argumentCount - 2 > maximumVertices ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }
    if ( !_MgfTokenValidator::isFloat(argumentValues.get(argumentCount - 1)) ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }
    double length = strtod(argumentValues.get(argumentCount - 1).c_str(), NULL);
    if ( length <= VSDK::EPSILON && length >= -VSDK::EPSILON ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    // Normal of the polygon, as the classic tessellation
    int numberOfVertices = argumentCount - 2;
    BOOLEAN hasNormals = FALSE;
    Vector3Dd normal(0.0, 0.0, 0.0);
    Vector3Dd previous(0.0, 0.0, 0.0);
    int i;
    for ( i = 0; i < numberOfVertices; i++ ) {
        polygonRef[i] = _MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(i + 1), stateRef);
        if ( polygonRef[i] == NULL ) {
            return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( i == 0 ) {
            continue;
        }
        if ( !_MgfTessellationMath::isNull(polygonRef[i]->getNormal(), VSDK::EPSILON) ) {
            hasNormals = TRUE;
        }
        Vector3Dd current = polygonRef[i]->getPoint().subtract(polygonRef[0]->getPoint());
        normal = normal.add(previous.crossProduct(current));
        previous = current;
    }
    if ( _MgfTessellationMath::normalizeAndGivePreviousNorm(&normal, VSDK::EPSILON) == 0.0 ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    // Local frame: the polygon on z = 0, extruded along +Z
    Vector3Dd w = length > 0.0 ? normal.multiply(-1.0) : normal;
    Vector3Dd u;
    Vector3Dd v;
    _MgfTessellationMath::mgfMakeAxes(&u, &v, &w, VSDK::EPSILON);
    _MgfBoundaryFaceEmitter emitter(polygonRef[0]->getPoint(), u, v, w, length < 0.0);

    ArrayList<Vector2Dd> base;
    for ( i = 0; i < numberOfVertices; i++ ) {
        Vector3Dd d = polygonRef[i]->getPoint().subtract(polygonRef[0]->getPoint());
        base.add(Vector2Dd(d.dotProduct(u), d.dotProduct(v)));
    }
    Prism prism(base, Math::abs(length));
    if ( !prism.hasValidParameters() ) {
        _MgfEntityControl::doWarning("prism base is not a simple polygon", stateRef);
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }
    /// OWN: new solid; deleted at the end of this function.
    PolyhedralBoundedSolid *solid = prism.exportToPolyhedralBoundedSolid();

    // C++ port note: the vertices and normals of a face are on the heap, as
    // their 48 KB do not fit in the stack of a DOS program
    /// OWN: deleted in this function.
    Vector3Dd *points = new Vector3Dd[_MgfBoundaryFaceEmitter::MAXIMUM_FACE_VERTICES];
    /// OWN: deleted in this function.
    Vector3Dd *normals = new Vector3Dd[_MgfBoundaryFaceEmitter::MAXIMUM_FACE_VERTICES];
    int errorCode = MgfError::MGF_OK;
    for ( long f = 0; f < solid->getPolygonsList().size() && errorCode == MgfError::MGF_OK; f++ ) {
        int faceSize = _MgfBoundaryFaceEmitter::faceVertices(solid, f, points, maximumVertices);
        if ( faceSize < 3 ) {
            errorCode = MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            break;
        }
        Vector3Dd faceNormal = _MgfBoundaryFaceEmitter::polygonNormal(faceSize, points);
        BOOLEAN wall = Math::abs(faceNormal.z()) < 0.5 * faceNormal.length();
        /// BORROW: array `normals`; valid in this function; never deleted here.
        const Vector3Dd *faceNormalsRef = NULL;
        if ( hasNormals && wall ) {
            // Each wall vertex takes the normal of its polygon vertex
            for ( int k = 0; k < faceSize; k++ ) {
                int closest = 0;
                double closestDistance = -1.0;
                for ( i = 0; i < numberOfVertices; i++ ) {
                    double dx = points[k].x() - base.get(i).x();
                    double dy = points[k].y() - base.get(i).y();
                    double distance = dx * dx + dy * dy;
                    if ( closestDistance < 0.0 || distance < closestDistance ) {
                        closest = i;
                        closestDistance = distance;
                    }
                }
                // The classic tessellation kept them as given, also when
                // the faces are reversed (and so their normals negated)
                normals[k] = length < 0.0 ? polygonRef[closest]->getNormal().multiply(-1.0) : polygonRef[closest]->getNormal();
            }
            faceNormalsRef = normals;
        }
        errorCode = emitter.emitFace(faceSize, points, faceNormalsRef, stateRef);
    }
    delete[] points;
    delete[] normals;
    delete solid;
    return errorCode;
}
