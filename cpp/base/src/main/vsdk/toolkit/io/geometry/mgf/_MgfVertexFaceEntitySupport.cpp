#include <cstdlib>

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
_MgfVertexFaceEntitySupport::transformXid(const _MgfTransformContext *xf) {
    return xf == nullptr ? 0L : xf->getId();
}

/**
Turns a surface primitive (sphere, torus, cylinder, ring, cone or prism)
into faces, through the VITRAL geometry of _MgfVitralPrimitiveTessellator
*/
int
_MgfVertexFaceEntitySupport::doDiscreteConic(const java::ArrayList<java::String> &argv, _MgfReaderState *state) {
    int en = _MgfEntity::number(argv.get(0));

    switch ( en ) {
        case _MgfEntity::SPHERE:
            return _MgfVitralPrimitiveTessellator::handleSphere(argv, state);
        case _MgfEntity::TORUS:
            return _MgfVitralPrimitiveTessellator::handleTorus(argv, state);
        case _MgfEntity::CYLINDER:
            return _MgfVitralPrimitiveTessellator::handleCylinder(argv, state);
        case _MgfEntity::RING:
            return _MgfVitralPrimitiveTessellator::handleRing(argv, state);
        case _MgfEntity::CONE:
            return _MgfVitralPrimitiveTessellator::handleCone(argv, state);
        case _MgfEntity::PRISM:
            return _MgfVitralPrimitiveTessellator::handlePrism(argv, state);
        default:
            Logger::reportMessage("_MgfVertexFaceEntitySupport", Logger::FATAL_ERROR, "mgf.c: doDiscreteConic", java::String::format("Unsupported geometry entity number %d", en));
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
_MgfVertexFaceEntitySupport::getVertex(const java::String &name, _MgfReaderState *state, Vector3Dd *point, double epsilon) {
    _MgfVertexContext *vp = _MgfVertexFaceEntitySupport::getNamedVertex(name, state);
    if ( vp == nullptr ) {
        return -1;
    }

    const long transformId = _MgfVertexFaceEntitySupport::transformXid(state->getTransforms().getCurrent());
    if ( vp->getBuilderVertex() < 0
         || vp->getClock() >= 1
         || vp->getTransformId() != transformId
         || _MgfTessellationMath::isNull(vp->getNormal(), epsilon) ) {
        // New vertex, or updated vertex or same vertex, but other transform, or
        // vertex without normal: create a new Vertex
        Vector3Dd vert;
        Vector3Dd norm;

        int handle;
        _MgfTransformationSupport::mgfTransformPoint(&vert, &vp->getPoint(), state);
        if ( _MgfTessellationMath::isNull(vp->getNormal(), epsilon) ) {
            handle = state->getGeometry().getSceneBuilder()->addVertex(vert, nullptr);
        } else {
            _MgfTransformationSupport::mgfTransformVector(&norm, &vp->getNormal(), state);
            handle = state->getGeometry().getSceneBuilder()->addVertex(vert, &norm);
        }
        vp->setBuilderVertex(handle, vert, transformId);
    }
    vp->markUsed();

    *point = vp->getBuilderPoint();
    return vp->getBuilderVertex();
}

/**
Gives the scene builder a triangle (vertex3 < 0) or a quadrilateral, with its
back face when the current material is two-sided
*/
void
_MgfVertexFaceEntitySupport::addFace(int vertex0, int vertex1, int vertex2, int vertex3, bool twoSided, const _MgfReaderState *state) {
    const int vertexHandles[4] = {vertex0, vertex1, vertex2, vertex3};
    const bool reversed = state->getTransforms().getCurrent() != nullptr && state->getTransforms().getCurrent()->isReversed();
    state->getGeometry().getSceneBuilder()->addFace(vertex3 < 0 ? 3 : 4, vertexHandles, reversed, twoSided);
}

/**
Computes the normal to the patch plane
*/
Vector3Dd *
_MgfVertexFaceEntitySupport::faceNormal(int numberOfVertices, const Vector3Dd *points, Vector3Dd *normal, double epsilon) {
    Vector3Dd cur;
    Vector3Dd n;

    n = Vector3Dd(0, 0, 0);
    cur = points[numberOfVertices - 1].subtract(points[0]);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        Vector3Dd prev = cur;
        cur = points[i].subtract(points[0]);
        n = n.withX(n.x() + ((prev.y() - cur.y()) * (prev.z() + cur.z())));
        n = n.withY(n.y() + ((prev.z() - cur.z()) * (prev.x() + cur.x())));
        n = n.withZ(n.z() + ((prev.x() - cur.x()) * (prev.y() + cur.y())));
    }
    double localNorm = n.length();

    if ( localNorm < epsilon ) {
        // Degenerate normal --> degenerate polygon
        return nullptr;
    }
    n = n.multiplyByInverse(static_cast<double>(localNorm), epsilon);
    *normal = n;

    return normal;
}

/**
Given a vector p in 3D space and an index i, which is X, Y
or Z, projects the vector on the YZ, XZ or XY plane respectively
*/
void
_MgfVertexFaceEntitySupport::vectorProject(Vector2Dd &r, const Vector3Dd &p, const CoordinateAxis i) {
    switch ( i ) {
        case CoordinateAxis::X:
            r = r.withX(p.y());
            r = r.withY(p.z());
            break;
        case CoordinateAxis::Y:
            r = r.withX(p.x());
            r = r.withY(p.z());
            break;
        case CoordinateAxis::Z:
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
bool
_MgfVertexFaceEntitySupport::faceIsConvex(int numberOfVertices, const Vector3Dd *points, const Vector3Dd *normal) {
    Vector2Dd v2d[MAXIMUM_FACE_VERTICES + 1];
    Vector2Dd p;
    Vector2Dd c;
    int i;

    int index = static_cast<CoordinateAxis>(normal->dominantAxis());
    for ( i = 0; i < numberOfVertices; i++ ) {
        vectorProject(v2d[i], points[i], static_cast<CoordinateAxis>(index));
    }

    p = Vector2Dd(v2d[3].x - v2d[2].x, v2d[3].y - v2d[2].y);
    c = Vector2Dd(v2d[0].x - v2d[3].x, v2d[0].y - v2d[3].y);
    int sign = (p.x * c.y > c.x * p.y) ? 1 : -1;

    for ( i = 1; i < numberOfVertices; i++ ) {
        p = Vector2Dd(c.x, c.y);
        c = Vector2Dd(v2d[i].x - v2d[i - 1].x, v2d[i].y - v2d[i - 1].y);
        if ( ((p.x * c.y > c.x * p.y) ? 1 : -1) != sign ) {
            return false;
        }
    }

    return true;
}

/**
Returns true if the 2D point p is inside the 2D triangle p1-p2-p3
*/
bool
_MgfVertexFaceEntitySupport::pointInsideTriangle2D(const Vector2Dd *p, const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, double epsilon) {
    // From Graphics Gems I, Didier Badouel, An Efficient Ray-Polygon Intersection, p390
    double u0 = p->x - p1->x;
    double v0 = p->y - p1->y;
    double u1 = p2->x - p1->x;
    double v1 = p2->y - p1->y;
    double u2 = p3->x - p1->x;
    double v2 = p3->y - p1->y;

    double a = 10.0;
    double b = 10.0; // Values large enough so the result would be false
    if ( java::Math::abs(u1) < epsilon ) {
        if ( java::Math::abs(u2) > epsilon && java::Math::abs(v1) > epsilon ) {
            b = u0 / u2;
            if ( b < epsilon || b > 1.0 - epsilon ) {
                return false;
            } else {
                a = (v0 - b * v2) / v1;
            }
        }
    } else {
        b = v2 * u1 - u2 * v1;
        if ( java::Math::abs(b) > epsilon ) {
            b = (v0 * u1 - u0 * v1) / b;
            if ( b < epsilon || b > 1.0 - epsilon ) {
                return false;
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
bool
_MgfVertexFaceEntitySupport::segmentsIntersect2D(const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, const Vector2Dd *p4, double epsilon) {
    double a;
    double b;
    double c;
    bool coLinear = false;

    // From Graphics Gems II, Mukesh Prasad, Intersection of Line Segments, p7
    double du = java::Math::abs(p2->x - p1->x);
    double dv = java::Math::abs(p2->y - p1->y);
    if ( du > epsilon || dv > epsilon ) {
        if ( dv > du ) {
            a = 1.0;
            b = -(p2->x - p1->x) / (p2->y - p1->y);
            c = -(p1->x + b * p1->y);
        } else {
            a = -(p2->y - p1->y) / (p2->x - p1->x);
            b = 1.0;
            c = -(a * p1->x + p1->y);
        }

        double r3 = a * p3->x + b * p3->y + c;
        double r4 = a * p4->x + b * p4->y + c;

        if ( java::Math::abs(r3) < epsilon && java::Math::abs(r4) < epsilon ) {
            coLinear = true;
        } else if ((r3 > -epsilon && r4 > -epsilon) || (r3 < epsilon && r4 < epsilon) ) {
            return false;
        }
    }

    if ( !coLinear ) {
        du = java::Math::abs(p4->x - p3->x);
        dv = java::Math::abs(p4->y - p3->y);
        if ( du > epsilon || dv > epsilon ) {
            if ( dv > du ) {
                a = 1.0;
                b = -(p4->x - p3->x) / (p4->y - p3->y);
                c = -(p3->x + b * p3->y);
            } else {
                a = -(p4->y - p3->y) / (p4->x - p3->x);
                b = 1.0;
                c = -(a * p3->x + p3->y);
            }

            double r1 = a * p1->x + b * p1->y + c;
            double r2 = a * p2->x + b * p2->y + c;

            if ( java::Math::abs(r1) < epsilon && java::Math::abs(r2) < epsilon ) {
                coLinear = true;
            } else if ( (r1 > -epsilon && r2 > -epsilon) || (r1 < epsilon && r2 < epsilon) ) {
                return false;
            }
        }
    }

    if ( !coLinear ) {
        return true;
    }

    return false; // Co-linear segments never intersect: do as if they are always
		          // a bit apart from each other
}

/**
Handles concave faces and faces with > 4 vertices. This routine started as an
ANSI-C version of face2tri, but I changed it a lot to make it more robust.
Inspiration comes from Burger and Gillis, Interactive Computer Graphics and
the (indispensable) Graphics Gems books
*/
void
_MgfVertexFaceEntitySupport::doComplexFace(int n, const int *v, const Vector3Dd *points, Vector3Dd *normal, bool twoSided, _MgfReaderState *state, double epsilon) {
    Vector3Dd center;

    center = Vector3Dd(0.0, 0.0, 0.0);
    for ( int i = 0; i < n; i++ ) {
        center = center.add(points[i]);
    }
    center = center.multiplyByInverse(static_cast<double>(n), epsilon);

    double maxD = center.distance(points[0]);
    int max = 0;
    for ( int i = 1; i < n; i++ ) {
        double d = center.distance(points[i]);
        if ( d > maxD ) {
            maxD = d;
            max = i;
        }
    }

    char out[MAXIMUM_FACE_VERTICES + 1];

    for ( int i = 0; i < n; i++ ) {
        out[i] = false;
    }

    int p1 = max;
    int p0 = p1 - 1;
    if ( p0 < 0 ) {
        p0 = n - 1;
    }
    int p2 = (p1 + 1) % n;
    *normal = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
    *normal = normal->normalized(epsilon);
    int index = static_cast<CoordinateAxis>(normal->dominantAxis());

    Vector2Dd q[MAXIMUM_FACE_VERTICES + 1];
    for ( int i = 0; i < n; i++ ) {
        vectorProject(q[i], points[i], static_cast<CoordinateAxis>(index));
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

            nn = points[p2].subtract(points[p1]).crossProduct(points[p0].subtract(points[p1]));
            a = nn.length();
            nn = nn.multiplyByInverse(static_cast<double>(a), epsilon);
            d = nn.distance(*normal);

            good = true;
            if ( d <= 1.0 ) {
                for ( int i = 0; i < n && good; i++ ) {
                    if ( out[i] || v[i] == v[p0] || v[i] == v[p1] || v[i] == v[p2] ) {
                        continue;
                    }

                    if ( pointInsideTriangle2D(&q[i], &q[p0], &q[p1], &q[p2], epsilon) ) {
                        good = false;
                    }

                    int j = (i + 1) % n;
                    if ( out[j] || v[j] == v[p0] ) {
                        continue;
                    }

                    if ( segmentsIntersect2D(&q[p2], &q[p0], &q[i], &q[j], epsilon) ) {
                        good = false;
                    }
                }
            }
        } while ( d > 1.0 || !good );

        if ( p0 == start ) {
            _MgfEntityControl::doError("mis-built polygonal face", state);
            return; // Don't stop parsing the input however
        }

        if ( java::Math::abs(a) > epsilon ) {
            // Avoid degenerate faces
            addFace(v[p0], v[p1], v[p2], -1, twoSided, state);
        }

        out[p1] = true;
        corners--;
    }
}

int
_MgfVertexFaceEntitySupport::handleFaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *state) {
    const int argc = static_cast<int>(argv.size());
    if ( argc < 4 ) {
        _MgfEntityControl::doError("too few vertices in face", state);
        return MgfError::MGF_OK; // Don't stop parsing the input
    }

    if ( argc - 1 > MAXIMUM_FACE_VERTICES ) {
        _MgfEntityControl::doWarning(
            "too many vertices in face (more than 100), skipped",
            state);
        return MgfError::MGF_OK; // No reason to stop parsing the input
    }

    // A new surface when the material changes, or when there is none (after
    // the end of an empty object)
    if ( !state->getGeometry().isInComplex()
         && (!state->getGeometry().isInSurface() || _MgfMaterialEntitySupport::mgfMaterialChanged(state->getMaterialSelection().getCurrentMaterial(), state)) ) {
        if ( state->getGeometry().isInSurface() ) {
            _MgfObjectNameSupport::mgfObjectSurfaceDone(state);
        }
        _MgfObjectNameSupport::mgfObjectNewSurface(state);
        _MgfMaterialEntitySupport::mgfGetCurrentMaterial(state->getConfiguration().isSingleSided(), state);
    }

    int v[MAXIMUM_FACE_VERTICES + 1];
    Vector3Dd points[MAXIMUM_FACE_VERTICES + 1];
    const bool twoSided = !state->getMaterialSelection().getCurrentMaterial()->isSided();

    for ( int i = 0; i < argc - 1; i++ ) {
        v[i] = getVertex(argv.get(i + 1), state, &points[i], VSDK::EPSILON);
        if ( v[i] < 0 ) {
            // This is however a reason to stop parsing the input
            return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
        }
        if ( twoSided ) {
            state->getGeometry().getSceneBuilder()->addBackVertex(v[i]);
        }
    }

    Vector3Dd normal;

    if ( !faceNormal(argc - 1, points, &normal, VSDK::EPSILON) ) {
        _MgfEntityControl::doWarning("degenerate face", state);
        return MgfError::MGF_OK; // Just ignore the generated face
    }

    if ( argc == 4 ) {
        // Triangles
        addFace(v[0], v[1], v[2], -1, twoSided, state);
    } else if ( argc == 5 && (state->getGeometry().isInComplex() || faceIsConvex(argc - 1, points, &normal)) ) {
        // Convex quadrilaterals
        addFace(v[0], v[1], v[2], v[3], twoSided, state);
    } else {
        // Concave quadrilaterals and more than 4 vertices
        doComplexFace(argc - 1, v, points, &normal, twoSided, state, VSDK::EPSILON);
    }

    return MgfError::MGF_OK;
}

int
_MgfVertexFaceEntitySupport::handleSurfaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *state) {
    if ( state->getGeometry().isInComplex() ) {
        // mgfEntitySphere calls mgfEntityCone
        return doDiscreteConic(argv, state);
    } else {
        state->getGeometry().setInComplex(true);
        if ( state->getGeometry().isInSurface() ) {
            _MgfObjectNameSupport::mgfObjectSurfaceDone(state);
        }
        _MgfObjectNameSupport::mgfObjectNewSurface(state);
        _MgfMaterialEntitySupport::mgfGetCurrentMaterial(state->getConfiguration().isSingleSided(), state);

        int errcode = doDiscreteConic(argv, state);

        _MgfObjectNameSupport::mgfObjectSurfaceDone(state);
        state->getGeometry().setInComplex(false);

        return errcode;
    }
}

/**
Handle a vertex entity
*/
int
_MgfVertexFaceEntitySupport::handleVertexEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state) {
    const int ac = static_cast<int>(av.size());
    _MgfVertexRegistry &vertices = state->getVertices();
    _MgfVertexContext *currentVertexContext = vertices.getCurrentVertex();
    const _MgfVertexContext *templateVertex;

    switch ( _MgfEntity::number(av.get(0)) ) {
        case _MgfEntity::VERTEX:
            // get/set vertex context
            if ( ac > 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( ac == 1 ) {
                // Set unnamed vertex context
                vertices.selectUnnamed();
                return MgfError::MGF_OK;
            }
            if ( !_MgfTokenValidator::isName(av.get(1)) ) {
                return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            currentVertexContext = vertices.find(av.get(1)); // Lookup context
            vertices.setCurrent(currentVertexContext);
            if ( ac == 2 ) {
                // Re-establish previous context
                if ( currentVertexContext == nullptr) {
                    return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
                }
                return MgfError::MGF_OK;
            }
            if ( av.get(2).charAt(0) != '=' || av.get(2).charAt(1) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            if ( currentVertexContext == nullptr  ) {
                // Create new vertex context
                currentVertexContext = vertices.create(av.get(1));
                vertices.setCurrent(currentVertexContext);
            }
            if ( ac == 3 ) {
                // Use default template
                *currentVertexContext = vertices.getDefaultVertexContext();
                return MgfError::MGF_OK;
            }
            templateVertex = vertices.find(av.get(3)); // Lookup template
            if ( templateVertex == nullptr) {
                return MgfError::MGF_ERROR_UNDEFINED_REFERENCE;
            }
            *currentVertexContext = *templateVertex;
            currentVertexContext->markChanged();
            return MgfError::MGF_OK;
        case _MgfEntity::MGF_POINT:
            // Set point
            if ( ac != 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) || !_MgfTokenValidator::isFloat(av.get(3)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            currentVertexContext->setPoint(Vector3Dd(strtod(av.get(1).c_str(), nullptr), strtod(av.get(2).c_str(), nullptr), strtod(av.get(3).c_str(), nullptr)));
            return MgfError::MGF_OK;
        case _MgfEntity::MGF_NORMAL:
            // Set normal
            if ( ac != 4 ) {
                return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
            }
            if ( !_MgfTokenValidator::isFloat(av.get(1)) || !_MgfTokenValidator::isFloat(av.get(2)) || !_MgfTokenValidator::isFloat(av.get(3)) ) {
                return MgfError::MGF_ERROR_ARGUMENT_TYPE;
            }
            {
                Vector3Dd normal(strtod(av.get(1).c_str(), nullptr), strtod(av.get(2).c_str(), nullptr), strtod(av.get(3).c_str(), nullptr));
                _MgfTessellationMath::normalizeAndGivePreviousNorm(&normal, VSDK::EPSILON);
                currentVertexContext->setNormal(normal);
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
_MgfVertexFaceEntitySupport::getNamedVertex(const java::String &name, _MgfReaderState *state) {
    return state->getVertices().find(name);
}

void
_MgfVertexFaceEntitySupport::initGeometryContextTables(_MgfReaderState *state) {
    state->getVertices().reset();
}
