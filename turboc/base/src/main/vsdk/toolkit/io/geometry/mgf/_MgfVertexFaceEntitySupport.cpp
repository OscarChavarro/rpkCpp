#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/CoordinateAxis.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexFaceEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectNameSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformationSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTessellationMath.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVitralPrimitiveTessellator.h"

long
_MgfVertexFaceEntitySupport::transformXid(const _MgfTransformContext *xfRef) {
    return xfRef == NULL ? 0L : xfRef->getId();
}

/**
Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
into faces, through the VITRAL geometry of _MgfVitralPrimitiveTessellator
*/
int
_MgfVertexFaceEntitySupport::doDiscreteConic(const ArrayList<String> &argv, _MgfReaderState *stateRef) {
    int en = _MgfEntity::number(argv.get(0));

    switch ( en ) {
        case _MgfEntity::SPHERE:
            return _MgfVitralPrimitiveTessellator::handleSphere(argv, stateRef);
        case _MgfEntity::TORUS:
            return _MgfVitralPrimitiveTessellator::handleTorus(argv, stateRef);
        case _MgfEntity::CYLINDER:
            return _MgfVitralPrimitiveTessellator::handleCylinder(argv, stateRef);
        case _MgfEntity::RING:
            return _MgfVitralPrimitiveTessellator::handleRing(argv, stateRef);
        case _MgfEntity::CONE:
            return _MgfVitralPrimitiveTessellator::handleCone(argv, stateRef);
        case _MgfEntity::PRISM:
            return _MgfVitralPrimitiveTessellator::handlePrism(argv, stateRef);
        default:
            // C++ port note: no String::format: the message is concatenated
            Logger::reportMessage("_MgfVertexFaceEntitySupport", Logger::FATAL_ERROR, "mgf.c: doDiscreteConic", String("Unsupported geometry entity number ") + String::valueOf(en));
    }
    return MgfError::MGF_ERROR_UNKNOWN_ENTITY; // Not reached: a FATAL_ERROR report throws
}

/**
Returns the scene builder handle of the vertex with the given name, under the
current transform, and its transformed point; -1 when the name is undefined.
The builder gets a new vertex when the named one is new or changed, when the
transform changed since its last use, or when it has no normal
*/
int
_MgfVertexFaceEntitySupport::getVertex(const String &name, _MgfReaderState *stateRef, Vector3Dd *pointRef, double epsilon) {
    /// BORROW: result of `_MgfVertexFaceEntitySupport::getNamedVertex`; valid in this function;
    /// never deleted here.
    _MgfVertexContext *vpRef = _MgfVertexFaceEntitySupport::getNamedVertex(name, stateRef);
    if ( vpRef == NULL ) {
        return -1;
    }

    const long transformId = _MgfVertexFaceEntitySupport::transformXid(stateRef->getTransforms().getCurrent());
    if ( vpRef->getBuilderVertex() < 0
         || vpRef->getClock() >= 1
         || vpRef->getTransformId() != transformId
         || _MgfTessellationMath::isNull(vpRef->getNormal(), epsilon) ) {
        // New vertex, or updated vertex or same vertex, but other transform, or
        // vertex without normal: create a new Vertex
        Vector3Dd vert;
        Vector3Dd norm;

        int handle;
        _MgfTransformationSupport::mgfTransformPoint(&vert, &vpRef->getPoint(), stateRef);
        if ( _MgfTessellationMath::isNull(vpRef->getNormal(), epsilon) ) {
            handle = stateRef->getGeometry().getSceneBuilder()->addVertex(vert, NULL);
        } else {
            _MgfTransformationSupport::mgfTransformVector(&norm, &vpRef->getNormal(), stateRef);
            handle = stateRef->getGeometry().getSceneBuilder()->addVertex(vert, &norm);
        }
        vpRef->setBuilderVertex(handle, vert, transformId);
    }
    vpRef->markUsed();

    *pointRef = vpRef->getBuilderPoint();
    return vpRef->getBuilderVertex();
}

/**
Gives the scene builder a triangle (vertex3 < 0) or a quadrilateral, with its
back face when the current material is two-sided
*/
void
_MgfVertexFaceEntitySupport::addFace(int vertex0, int vertex1, int vertex2, int vertex3, BOOLEAN twoSided, const _MgfReaderState *stateRef) {
    const int vertexHandles[4] = {vertex0, vertex1, vertex2, vertex3};
    const BOOLEAN reversed = stateRef->getTransforms().getCurrent() != NULL && stateRef->getTransforms().getCurrent()->isReversed();
    stateRef->getGeometry().getSceneBuilder()->addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
}

/**
Computes the normal to the patch plane
*/
Vector3Dd *
_MgfVertexFaceEntitySupport::faceNormal(int numberOfVertices, const Vector3Dd *pointsRef, Vector3Dd *normalRef, double epsilon) {
    Vector3Dd cur;
    Vector3Dd n;

    n = Vector3Dd(0, 0, 0);
    cur = pointsRef[numberOfVertices - 1].subtract(pointsRef[0]);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        Vector3Dd prev = cur;
        cur = pointsRef[i].subtract(pointsRef[0]);
        n = n.withX(n.x() + ((prev.y() - cur.y()) * (prev.z() + cur.z())));
        n = n.withY(n.y() + ((prev.z() - cur.z()) * (prev.x() + cur.x())));
        n = n.withZ(n.z() + ((prev.x() - cur.x()) * (prev.y() + cur.y())));
    }
    double localNorm = n.length();

    if ( localNorm < epsilon ) {
        // Degenerate normal --> degenerate polygon
        return NULL;
    }
    n = n.multiplyByInverse((double)(localNorm), epsilon);
    *normalRef = n;

    return normalRef;
}

/**
Given a vector p in 3D space and an index i, which is X, Y
or Z, projects the vector on the YZ, XZ or XY plane respectively
*/
void
_MgfVertexFaceEntitySupport::vectorProject(Vector2Dd &r, const Vector3Dd &p, const CoordinateAxis i) {
    switch ( i ) {
        case X:
            r = r.withX(p.y());
            r = r.withY(p.z());
            break;
        case Y:
            r = r.withX(p.x());
            r = r.withY(p.z());
            break;
        case Z:
            r = r.withX(p.x());
            r = r.withY(p.y());
            break;
        default:
            break;
    }
}

/**
Tests whether the polygon is convex or concave. This is accomplished by projecting
onto the coordinate plane "most parallel" to the polygon and checking the signs
the cross product of succeeding edges: the signs are all equal for a convex polygon
*/
BOOLEAN
_MgfVertexFaceEntitySupport::faceIsConvex(int numberOfVertices, const Vector3Dd *pointsRef, const Vector3Dd *normalRef) {
    Vector2Dd v2d[MAXIMUM_FACE_VERTICES + 1];
    Vector2Dd p;
    Vector2Dd c;
    int i;

    int index = (CoordinateAxis)(normalRef->dominantAxis());
    for ( i = 0; i < numberOfVertices; i++ ) {
        vectorProject(v2d[i], pointsRef[i], (CoordinateAxis)(index));
    }

    p = Vector2Dd(v2d[3].x() - v2d[2].x(), v2d[3].y() - v2d[2].y());
    c = Vector2Dd(v2d[0].x() - v2d[3].x(), v2d[0].y() - v2d[3].y());
    int sign = (p.x() * c.y() > c.x() * p.y()) ? 1 : -1;

    for ( i = 1; i < numberOfVertices; i++ ) {
        p = Vector2Dd(c.x(), c.y());
        c = Vector2Dd(v2d[i].x() - v2d[i - 1].x(), v2d[i].y() - v2d[i - 1].y());
        if ( ((p.x() * c.y() > c.x() * p.y()) ? 1 : -1) != sign ) {
            return FALSE;
        }
    }

    return TRUE;
}

/**
Returns true if the 2D point p is inside the 2D triangle p1-p2-p3
*/
BOOLEAN
_MgfVertexFaceEntitySupport::pointInsideTriangle2D(const Vector2Dd *pRef, const Vector2Dd *p1Ref, const Vector2Dd *p2Ref, const Vector2Dd *p3Ref, double epsilon) {
    // From Graphics Gems I, Didier Badouel, An Efficient Ray-Polygon Intersection, p390
    double u0 = pRef->x() - p1Ref->x();
    double v0 = pRef->y() - p1Ref->y();
    double u1 = p2Ref->x() - p1Ref->x();
    double v1 = p2Ref->y() - p1Ref->y();
    double u2 = p3Ref->x() - p1Ref->x();
    double v2 = p3Ref->y() - p1Ref->y();

    double a = 10.0;
    double b = 10.0; // Values large enough so the result would be false
    if ( Math::abs(u1) < epsilon ) {
        if ( Math::abs(u2) > epsilon && Math::abs(v1) > epsilon ) {
            b = u0 / u2;
            if ( b < epsilon || b > 1.0 - epsilon ) {
                return FALSE;
            } else {
                a = (v0 - b * v2) / v1;
            }
        }
    } else {
        b = v2 * u1 - u2 * v1;
        if ( Math::abs(b) > epsilon ) {
            b = (v0 * u1 - u0 * v1) / b;
            if ( b < epsilon || b > 1.0 - epsilon ) {
                return FALSE;
            } else {
                a = (u0 - b * u2) / u1;
            }
        }
    }

    return (a >= epsilon && a <= 1.0 - epsilon && (a + b) <= 1.0 - epsilon);
}

/**
Returns true if the 2D segments p1-p2 and p3-p4 intersect
*/
BOOLEAN
_MgfVertexFaceEntitySupport::segmentsIntersect2D(const Vector2Dd *p1Ref, const Vector2Dd *p2Ref, const Vector2Dd *p3Ref, const Vector2Dd *p4Ref, double epsilon) {
    double a;
    double b;
    double c;
    BOOLEAN coLinear = FALSE;

    // From Graphics Gems II, Mukesh Prasad, Intersection of Line Segments, p7
    double du = Math::abs(p2Ref->x() - p1Ref->x());
    double dv = Math::abs(p2Ref->y() - p1Ref->y());
    if ( du > epsilon || dv > epsilon ) {
        if ( dv > du ) {
            a = 1.0;
            b = -(p2Ref->x() - p1Ref->x()) / (p2Ref->y() - p1Ref->y());
            c = -(p1Ref->x() + b * p1Ref->y());
        } else {
            a = -(p2Ref->y() - p1Ref->y()) / (p2Ref->x() - p1Ref->x());
            b = 1.0;
            c = -(a * p1Ref->x() + p1Ref->y());
        }

        double r3 = a * p3Ref->x() + b * p3Ref->y() + c;
        double r4 = a * p4Ref->x() + b * p4Ref->y() + c;

        if ( Math::abs(r3) < epsilon && Math::abs(r4) < epsilon ) {
            coLinear = TRUE;
        } else if ((r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon) ) {
            return FALSE;
        }
    }

    if ( !coLinear ) {
        du = Math::abs(p4Ref->x() - p3Ref->x());
        dv = Math::abs(p4Ref->y() - p3Ref->y());
        if ( du > epsilon || dv > epsilon ) {
            if ( dv > du ) {
                a = 1.0;
                b = -(p4Ref->x() - p3Ref->x()) / (p4Ref->y() - p3Ref->y());
                c = -(p3Ref->x() + b * p3Ref->y());
            } else {
                a = -(p4Ref->y() - p3Ref->y()) / (p4Ref->x() - p3Ref->x());
                b = 1.0;
                c = -(a * p3Ref->x() + p3Ref->y());
            }

            double r1 = a * p1Ref->x() + b * p1Ref->y() + c;
            double r2 = a * p2Ref->x() + b * p2Ref->y() + c;

            if ( Math::abs(r1) < epsilon && Math::abs(r2) < epsilon ) {
                coLinear = TRUE;
            } else if ( (r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon) ) {
                return FALSE;
            }
        }
    }

    if ( !coLinear ) {
        return TRUE;
    }

    return FALSE; // Co-linear segments never intersect: do as if they are always
		          // a bit apart from each other
}

/**
Handles concave faces and faces with > 4 vertices. This routine started as an
ANSI-C version of face2tri, but I changed it a lot to make it more robust.
Inspiration comes from Burger and Gillis, Interactive Computer Graphics and
the (indispensable) Graphics Gems books
*/
void
_MgfVertexFaceEntitySupport::doComplexFace(int n, const int *vRef, const Vector3Dd *pointsRef, Vector3Dd *normalRef, BOOLEAN twoSided, _MgfReaderState *stateRef, double epsilon) {
    Vector3Dd center;
    int i;

    center = Vector3Dd(0.0, 0.0, 0.0);
    for ( i = 0; i < n; i++ ) {
        center = center.add(pointsRef[i]);
    }
    center = center.multiplyByInverse((double)(n), epsilon);

    double maxD = center.distance(pointsRef[0]);
    int max = 0;
    for ( i = 1; i < n; i++ ) {
        double d = center.distance(pointsRef[i]);
        if ( d > maxD ) {
            maxD = d;
            max = i;
        }
    }

    char out[MAXIMUM_FACE_VERTICES + 1];

    for ( i = 0; i < n; i++ ) {
        out[i] = FALSE;
    }

    int p1 = max;
    int p0 = p1 - 1;
    if ( p0 < 0 ) {
        p0 = n - 1;
    }
    int p2 = (p1 + 1) % n;
    *normalRef = pointsRef[p2].subtract(pointsRef[p1]).crossProduct(pointsRef[p0].subtract(pointsRef[p1]));
    *normalRef = normalRef->normalized(epsilon);
    int index = (CoordinateAxis)(normalRef->dominantAxis());

    Vector2Dd q[MAXIMUM_FACE_VERTICES + 1];
    for ( i = 0; i < n; i++ ) {
        vectorProject(q[i], pointsRef[i], (CoordinateAxis)(index));
    }

    int good;
    int corners = n;
    Vector3Dd nn;

    p0 = -1;
    while ( corners >= 3 ) {
        int start = p0;
        double d;
        double a = 0.0;

        do {
            p0 = (p0 + 1) % n;
            while ( out[p0] ) {
                p0 = (p0 + 1) % n;
            }

            p1 = (p0 + 1) % n;
            while ( out[p1] ) {
                p1 = (p1 + 1) % n;
            }

            p2 = (p1 + 1) % n;
            while ( out[p2] ) {
                p2 = (p2 + 1) % n;
            }

            if ( p0 == start ) {
                break;
            }

            nn = pointsRef[p2].subtract(pointsRef[p1]).crossProduct(pointsRef[p0].subtract(pointsRef[p1]));
            a = nn.length();
            nn = nn.multiplyByInverse((double)(a), epsilon);
            d = nn.distance(*normalRef);

            good = TRUE;
            if ( d <= 1.0 ) {
                for ( int i = 0; i < n && good; i++ ) {
                    if ( out[i] || vRef[i] == vRef[p0] || vRef[i] == vRef[p1] || vRef[i] == vRef[p2] ) {
                        continue;
                    }

                    if ( pointInsideTriangle2D(&q[i], &q[p0], &q[p1], &q[p2], epsilon) ) {
                        good = FALSE;
                    }

                    int j = (i + 1) % n;
                    if ( out[j] || vRef[j] == vRef[p0] ) {
                        continue;
                    }

                    if ( segmentsIntersect2D(&q[p2], &q[p0], &q[i], &q[j], epsilon) ) {
                        good = FALSE;
                    }
                }
            }
        } while ( d > 1.0 || !good );

        if ( p0 == start ) {
            _MgfEntityControl::doError("mis-built polygonal face", stateRef);
            return; // Don't stop parsing the input however
        }

        if ( Math::abs(a) > epsilon ) {
            // Avoid degenerate faces
            addFace(vRef[p0], vRef[p1], vRef[p2], -1, twoSided, stateRef);
        }

        out[p1] = TRUE;
        corners--;
    }
}

int
_MgfVertexFaceEntitySupport::handleFaceEntity(const ArrayList<String> &argv, _MgfReaderState *stateRef) {
    const int argc = (int)(argv.size());
    if ( argc < 4 ) {
        _MgfEntityControl::doError("too few vertices in face", stateRef);
        return MgfError::MGF_OK; // Don't stop parsing the input
    }

    if ( argc - 1 > MAXIMUM_FACE_VERTICES ) {
        _MgfEntityControl::doWarning(
            "too many vertices in face (more than 100), skipped",
            stateRef);
        return MgfError::MGF_OK; // No reason to stop parsing the input
    }

    // A new surface when the material changes, or when there is none (after
    // the end of an empty object)
    if ( !stateRef->getGeometry().isInComplex()
         && (!stateRef->getGeometry().isInSurface() || _MgfMaterialEntitySupport::mgfMaterialChanged(stateRef->getMaterialSelection().getCurrentMaterial(), stateRef)) ) {
        if ( stateRef->getGeometry().isInSurface() ) {
            _MgfObjectNameSupport::mgfObjectSurfaceDone(stateRef);
        }
        _MgfObjectNameSupport::mgfObjectNewSurface(stateRef);
        _MgfMaterialEntitySupport::mgfGetCurrentMaterial(stateRef->getConfiguration().isSingleSided(), stateRef);
    }

    int v[MAXIMUM_FACE_VERTICES + 1];
    Vector3Dd points[MAXIMUM_FACE_VERTICES + 1];
    const BOOLEAN twoSided = !stateRef->getMaterialSelection().getCurrentMaterial()->isSided();

    for ( int i = 0; i < argc - 1; i++ ) {
        v[i] = getVertex(argv.get(i + 1), stateRef, &points[i], VSDK::EPSILON);
        if ( v[i] < 0 ) {
            // This is however a reason to stop parsing the input
            return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( twoSided ) {
            stateRef->getGeometry().getSceneBuilder()->addBackVertex(v[i]);
        }
    }

    Vector3Dd normal;

    if ( !faceNormal(argc - 1, points, &normal, VSDK::EPSILON) ) {
        _MgfEntityControl::doWarning("degenerate face", stateRef);
        return MgfError::MGF_OK; // Just ignore the generated face
    }

    if ( argc == 4 ) {
        // Triangles
        addFace(v[0], v[1], v[2], -1, twoSided, stateRef);
    } else if ( argc == 5 && (stateRef->getGeometry().isInComplex() || faceIsConvex(argc - 1, points, &normal)) ) {
        // Convex quadrilaterals
        addFace(v[0], v[1], v[2], v[3], twoSided, stateRef);
    } else {
        // Concave quadrilaterals and more than 4 vertices
        doComplexFace(argc - 1, v, points, &normal, twoSided, stateRef, VSDK::EPSILON);
    }

    return MgfError::MGF_OK;
}

int
_MgfVertexFaceEntitySupport::handleSurfaceEntity(const ArrayList<String> &argv, _MgfReaderState *stateRef) {
    if ( stateRef->getGeometry().isInComplex() ) {
        // mgfEntitySphere calls mgfEntityCone
        return doDiscreteConic(argv, stateRef);
    } else {
        stateRef->getGeometry().setInComplex(TRUE);
        if ( stateRef->getGeometry().isInSurface() ) {
            _MgfObjectNameSupport::mgfObjectSurfaceDone(stateRef);
        }
        _MgfObjectNameSupport::mgfObjectNewSurface(stateRef);
        _MgfMaterialEntitySupport::mgfGetCurrentMaterial(stateRef->getConfiguration().isSingleSided(), stateRef);

        int errcode = doDiscreteConic(argv, stateRef);

        _MgfObjectNameSupport::mgfObjectSurfaceDone(stateRef);
        stateRef->getGeometry().setInComplex(FALSE);

        return errcode;
    }
}

/**
Handle a vertex entity
*/
int
_MgfVertexFaceEntitySupport::handleVertexEntity(const ArrayList<String> &av, _MgfReaderState *stateRef) {
    const int ac = (int)(av.size());
    _MgfVertexRegistry &vertices = stateRef->getVertices();
    /// ARENA: vertex of the registry of the reader state; deleted by the registry; null after a
    /// failed lookup.
    _MgfVertexContext *currentVertexContextRef = vertices.getCurrentVertex();
    /// BORROW: result of `_MgfVertexRegistry::find`; valid in this function; never deleted here.
    const _MgfVertexContext *templateVertexRef;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::VERTEX:
            // get/set vertex context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( ac == 1 ) {
                // Set unnamed vertex context
                vertices.selectUnnamed();
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
            }
            currentVertexContextRef = vertices.find(av.get(1)); // Lookup context
            vertices.setCurrent(currentVertexContextRef);
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( currentVertexContextRef == NULL) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( currentVertexContextRef == NULL  ) {
                // Create new vertex context
                currentVertexContextRef = vertices.create(av.get(1));
                vertices.setCurrent(currentVertexContextRef);
            }
            if ( ac == 3 ) {
                // Use default template
                *currentVertexContextRef = vertices.getDefaultVertexContext();
                return MgfError::MGF_OK;
            }
            templateVertexRef = vertices.find(av.get(3)); // Lookup template
            if ( templateVertexRef == NULL) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *currentVertexContextRef = *templateVertexRef;
            currentVertexContextRef->markChanged();
            return MgfError::MGF_OK;
        case _MgfEntity::MGF_POINT:
            // Set point
            if ( ac != 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) || !_MgfTokenValidator::isFloat(av.get(3)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            currentVertexContextRef->setPoint(Vector3Dd(strtod(av.get(1).c_str(), NULL), strtod(av.get(2).c_str(), NULL), strtod(av.get(3).c_str(), NULL)));
            return MgfError::MGF_OK;
        case _MgfEntity::MGF_NORMAL:
            // Set normal
            if ( ac != 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) || !_MgfTokenValidator::isFloat(av.get(3)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            {
                Vector3Dd normal(strtod(av.get(1).c_str(), NULL), strtod(av.get(2).c_str(), NULL), strtod(av.get(3).c_str(), NULL));
                _MgfTessellationMath::normalizeAndGivePreviousNorm(&normal, VSDK::EPSILON);
                currentVertexContextRef->setNormal(normal);
            }
            return MgfError::MGF_OK;
        default:
            break;
    }
    return MgfError::MGF_ERROR_UNKNOWN_ENTITY;
}

/**
Get a named vertex
*/
_MgfVertexContext *
_MgfVertexFaceEntitySupport::getNamedVertex(const String &name, _MgfReaderState *stateRef) {
    return stateRef->getVertices().find(name);
}

void
_MgfVertexFaceEntitySupport::initGeometryContextTables(_MgfReaderState *stateRef) {
    stateRef->getVertices().reset();
}
