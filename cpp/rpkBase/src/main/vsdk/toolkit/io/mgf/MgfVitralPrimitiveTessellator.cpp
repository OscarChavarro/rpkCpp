#include <cstdlib>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/io/context/ParseErrorContext.h"
#include "vsdk/toolkit/io/context/ReaderContext.h"
#include "vsdk/toolkit/io/context/TokenValidationContext.h"
#include "vsdk/toolkit/io/mgf/MgfBoundaryFaceEmitter.h"
#include "vsdk/toolkit/io/mgf/MgfEntityControl.h"
#include "vsdk/toolkit/io/mgf/MgfSurfaceNormalModel.h"
#include "vsdk/toolkit/io/mgf/MgfTessellationMath.h"
#include "vsdk/toolkit/io/mgf/MgfVertexFaceEntitySupport.h"
#include "vsdk/toolkit/io/mgf/MgfVitralPrimitiveTessellator.h"

int
MgfVitralPrimitiveTessellator::circleDivisions(const ParseRuntimeContext *context) {
    return 4 * java::Math::max(1, context->numberOfQuarterCircleDivisions);
}

/**
sph center radius
*/
int
MgfVitralPrimitiveTessellator::handleSphere(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    if ( argumentCount != 3 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    const VertexContext *center = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), context);
    if ( center == nullptr ) {
        return ParseErrorContext::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( !TokenValidationContext::isFloat(argumentValues.get(2)) ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }
    double radius = strtod(argumentValues.get(2).c_str(), nullptr);
    if ( java::Math::abs(radius) <= VSDK::EPSILON ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    // As the classic tessellation, the axis of the sphere is +Z
    Vector3Dd u;
    Vector3Dd v;
    Vector3Dd w(0.0, 0.0, 1.0);
    MgfTessellationMath::mgfMakeAxes(&u, &v, &w, VSDK::EPSILON);

    int n = circleDivisions(context);
    Sphere sphere(java::Math::abs(radius));
    PolyhedralBoundedSolid *solid = sphere.exportToPolyhedralBoundedSolid(n, n / 2, true);
    MgfBoundaryFaceEmitter emitter(center->p, u, v, w, radius < 0.0);
    int errorCode = emitter.emitSolid(solid, MgfSurfaceNormalModel::sphere(), context, Numeric::EPSILON);
    delete solid;
    return errorCode;
}

/**
cyl bottomCenter radius topCenter: a cone with equal radii
*/
int
MgfVitralPrimitiveTessellator::handleCylinder(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    if ( argumentCount != 4 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    java::ArrayList<java::String> coneArguments;
    coneArguments.ensureCapacity(5);
    coneArguments.add(context->entityNames[EntityTypeContext::CONE]);
    coneArguments.add(argumentValues.get(1));
    coneArguments.add(argumentValues.get(2));
    coneArguments.add(argumentValues.get(3));
    coneArguments.add(argumentValues.get(2));
    return handleCone(coneArguments, context);
}

/**
cone center1 radius1 center2 radius2: the open lateral surface of a cone.
Radii of opposite signs are illegal, one radius may be 0 (the apex) and
negative radii turn the surface inwards
*/
int
MgfVitralPrimitiveTessellator::handleCone(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    if ( argumentCount != 5 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    const VertexContext *v1Context = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), context);
    const VertexContext *v2Context = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(3), context);
    if ( v1Context == nullptr || v2Context == nullptr ) {
        return ParseErrorContext::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( !TokenValidationContext::isFloat(argumentValues.get(2)) || !TokenValidationContext::isFloat(argumentValues.get(4)) ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }
    double radius1 = strtod(argumentValues.get(2).c_str(), nullptr);
    Numeric::roundDeltaToZero(radius1, VSDK::EPSILON);
    double radius2 = strtod(argumentValues.get(4).c_str(), nullptr);
    Numeric::roundDeltaToZero(radius2, VSDK::EPSILON);

    if ( radius1 == 0.0 && radius2 == 0.0 ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    if ( radius1 != 0.0 && radius2 != 0.0 && ((radius1 < 0.0) != (radius2 < 0.0)) ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    // The base of the VITRAL cone is the end with the non zero radius,
    // the classic tessellation took the end 2 when it could
    if ( radius2 == 0.0 ) {
        return emitCone(v1Context->p, radius1, v2Context->p, radius2, context, Numeric::EPSILON);
    }
    return emitCone(v2Context->p, radius2, v1Context->p, radius1, context, Numeric::EPSILON);
}

int
MgfVitralPrimitiveTessellator::emitCone(
    const Vector3Dd &bottomCenter,
    double bottomRadius,
    const Vector3Dd &topCenter,
    double topRadius,
    ParseRuntimeContext *context,
    double epsilon)
{
    Vector3Dd w(topCenter.x() - bottomCenter.x(), topCenter.y() - bottomCenter.y(), topCenter.z() - bottomCenter.z());
    double height = MgfTessellationMath::normalizeAndGivePreviousNorm(&w, epsilon);
    if ( Numeric::doubleEqual(height, 0.0, epsilon) ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    Vector3Dd u;
    Vector3Dd v;
    MgfTessellationMath::mgfMakeAxes(&u, &v, &w, epsilon);

    bool inwards = bottomRadius < 0.0;
    double bottom = java::Math::abs(bottomRadius);
    double top = java::Math::abs(topRadius);
    Cone cone(bottom, top, height);
    PolyhedralBoundedSolid *solid = cone.exportToPolyhedralBoundedSolid(circleDivisions(context), 1, false);
    MgfBoundaryFaceEmitter emitter(bottomCenter, u, v, w, inwards);
    int errorCode = emitter.emitSolid(solid, MgfSurfaceNormalModel::coneLamina(bottom, top, height), context, epsilon);
    delete solid;
    return errorCode;
}

/**
torus center minorRadius maxRadius: the center vertex gives the axis as its
normal. The distance from the axis goes from the first radius to the second
one; both negative turn the surface inwards
*/
int
MgfVitralPrimitiveTessellator::handleTorus(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    if ( argumentCount != 4 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    const VertexContext *center = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), context);
    if ( center == nullptr ) {
        return ParseErrorContext::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( MgfTessellationMath::isNull(center->n, VSDK::EPSILON) ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    if ( !TokenValidationContext::isFloat(argumentValues.get(2)) || !TokenValidationContext::isFloat(argumentValues.get(3)) ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }
    double minRadius = strtod(argumentValues.get(2).c_str(), nullptr);
    Numeric::roundDeltaToZero(minRadius, VSDK::EPSILON);
    double maxRadius = strtod(argumentValues.get(3).c_str(), nullptr);
    if ( minRadius == 0.0 || (minRadius > 0.0 ? maxRadius - minRadius : minRadius - maxRadius) <= 0.0 ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    Vector3Dd u;
    Vector3Dd v;
    MgfTessellationMath::mgfMakeAxes(&u, &v, &center->n, VSDK::EPSILON);

    double majorRadius = java::Math::abs(0.5 * (minRadius + maxRadius));
    double tubeRadius = java::Math::abs(0.5 * (maxRadius - minRadius));
    int n = circleDivisions(context);
    Torus torus(majorRadius, tubeRadius);
    PolyhedralBoundedSolid *solid = torus.exportToPolyhedralBoundedSolid(n, n);
    MgfBoundaryFaceEmitter emitter(center->p, u, v, center->n, minRadius < 0.0);
    int errorCode = emitter.emitSolid(solid, MgfSurfaceNormalModel::torus(majorRadius), context, Numeric::EPSILON);
    delete solid;
    return errorCode;
}

/**
ring center innerRadius outerRadius: a planar disk (inner radius 0) or
annulus facing the normal of the center vertex
*/
int
MgfVitralPrimitiveTessellator::handleRing(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    if ( argumentCount != 4 ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    const VertexContext *center = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(1), context);
    if ( center == nullptr ) {
        return ParseErrorContext::MGF_ERROR_UNDEFINED_REFERENCE;
    }
    if ( MgfTessellationMath::isNull(center->n, VSDK::EPSILON) ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    if ( !TokenValidationContext::isFloat(argumentValues.get(2)) || !TokenValidationContext::isFloat(argumentValues.get(3)) ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }
    double minRadius = strtod(argumentValues.get(2).c_str(), nullptr);
    Numeric::roundDeltaToZero(minRadius, VSDK::EPSILON);
    double maxRadius = strtod(argumentValues.get(3).c_str(), nullptr);
    if ( minRadius < 0.0 || maxRadius <= minRadius ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    Vector3Dd u;
    Vector3Dd v;
    MgfTessellationMath::mgfMakeAxes(&u, &v, &center->n, VSDK::EPSILON);

    double innerRadius = Numeric::doubleEqual(minRadius, 0.0, VSDK::EPSILON) ? 0.0 : minRadius;
    PolyhedralBoundedSolid *solid = Tube::createWasherLamina(innerRadius, maxRadius, 0.0, circleDivisions(context), true);
    MgfBoundaryFaceEmitter emitter(center->p, u, v, center->n, false);
    int errorCode = emitter.emitSolid(solid, MgfSurfaceNormalModel::flatLamina(), context, Numeric::EPSILON);
    delete solid;
    return errorCode;
}

/**
prism v1 v2 ... vn length: the polygon v1 .. vn (counterclockwise around its
normal) extruded `length` units against its normal; a negative length
extrudes it along the normal, with the surface facing inwards. The walls
take the normals of the vertices of the polygon, if any of them has one
*/
int
MgfVitralPrimitiveTessellator::handlePrism(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context) {
    const int argumentCount = static_cast<int>(argumentValues.size());
    const int maximumVertices = ReaderContext::MGF_MAXIMUM_ARGUMENT_COUNT - 2;
    const VertexContext *polygon[ReaderContext::MGF_MAXIMUM_ARGUMENT_COUNT];

    if ( argumentCount < 5 || argumentCount - 2 > maximumVertices ) {
        return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
    }
    if ( !TokenValidationContext::isFloat(argumentValues.get(argumentCount - 1)) ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }
    double length = strtod(argumentValues.get(argumentCount - 1).c_str(), nullptr);
    if ( length <= VSDK::EPSILON && length >= -VSDK::EPSILON ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    // Normal of the polygon, as the classic tessellation
    int numberOfVertices = argumentCount - 2;
    bool hasNormals = false;
    Vector3Dd normal(0.0, 0.0, 0.0);
    Vector3Dd previous(0.0, 0.0, 0.0);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        polygon[i] = MgfVertexFaceEntitySupport::getNamedVertex(argumentValues.get(i + 1), context);
        if ( polygon[i] == nullptr ) {
            return ParseErrorContext::MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( i == 0 ) {
            continue;
        }
        if ( !MgfTessellationMath::isNull(polygon[i]->n, VSDK::EPSILON) ) {
            hasNormals = true;
        }
        Vector3Dd current = polygon[i]->p.subtract(polygon[0]->p);
        normal = normal.add(previous.crossProduct(current));
        previous = current;
    }
    if ( MgfTessellationMath::normalizeAndGivePreviousNorm(&normal, VSDK::EPSILON) == 0.0 ) {
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }

    // Local frame: the polygon on z = 0, extruded along +Z
    Vector3Dd w = length > 0.0 ? normal.multiply(-1.0) : normal;
    Vector3Dd u;
    Vector3Dd v;
    MgfTessellationMath::mgfMakeAxes(&u, &v, &w, VSDK::EPSILON);
    MgfBoundaryFaceEmitter emitter(polygon[0]->p, u, v, w, length < 0.0);

    java::ArrayList<Vector2Dd> base;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        Vector3Dd d = polygon[i]->p.subtract(polygon[0]->p);
        base.add(Vector2Dd(d.dotProduct(u), d.dotProduct(v)));
    }
    Prism prism(base, java::Math::abs(length));
    if ( !prism.hasValidParameters() ) {
        MgfEntityControl::doWarning("prism base is not a simple polygon", context);
        return ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
    }
    PolyhedralBoundedSolid *solid = prism.exportToPolyhedralBoundedSolid();

    Vector3Dd points[ReaderContext::MGF_MAXIMUM_ARGUMENT_COUNT];
    Vector3Dd normals[ReaderContext::MGF_MAXIMUM_ARGUMENT_COUNT];
    int errorCode = ParseErrorContext::MGF_OK;
    for ( long f = 0; f < solid->getPolygonsList().size() && errorCode == ParseErrorContext::MGF_OK; f++ ) {
        int faceSize = MgfBoundaryFaceEmitter::faceVertices(solid, f, points, maximumVertices);
        if ( faceSize < 3 ) {
            errorCode = ParseErrorContext::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            break;
        }
        Vector3Dd faceNormal = MgfBoundaryFaceEmitter::polygonNormal(faceSize, points);
        bool wall = java::Math::abs(faceNormal.z()) < 0.5 * faceNormal.length();
        const Vector3Dd *faceNormals = nullptr;
        if ( hasNormals && wall ) {
            // Each wall vertex takes the normal of its polygon vertex
            for ( int k = 0; k < faceSize; k++ ) {
                int closest = 0;
                double closestDistance = -1.0;
                for ( int i = 0; i < numberOfVertices; i++ ) {
                    double dx = points[k].x() - base.get(i).x;
                    double dy = points[k].y() - base.get(i).y;
                    double distance = dx * dx + dy * dy;
                    if ( closestDistance < 0.0 || distance < closestDistance ) {
                        closest = i;
                        closestDistance = distance;
                    }
                }
                // The classic tessellation kept them as given, also when
                // the faces are reversed (and so their normals negated)
                normals[k] = length < 0.0 ? polygon[closest]->n.multiply(-1.0) : polygon[closest]->n;
            }
            faceNormals = normals;
        }
        errorCode = emitter.emitFace(faceSize, points, faceNormals, context);
    }
    delete solid;
    return errorCode;
}
