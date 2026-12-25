#include "vsdk/toolkit/common/VSDK.h"
#include <stdio.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/CircularArrayList.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTessellationMath.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfBoundaryFaceEmitter.h"

_MgfBoundaryFaceEmitter::_MgfBoundaryFaceEmitter(
    const Vector3Dd &origin,
    const Vector3Dd &u,
    const Vector3Dd &v,
    const Vector3Dd &w,
    BOOLEAN reversed):
    origin(origin),
    u(u),
    v(v),
    w(w),
    reversed(reversed)
{
}

Vector3Dd
_MgfBoundaryFaceEmitter::toMgfPoint(const Vector3Dd &localPoint) const {
    return Vector3Dd(
        origin.x() + localPoint.x() * u.x() + localPoint.y() * v.x() + localPoint.z() * w.x(),
        origin.y() + localPoint.x() * u.y() + localPoint.y() * v.y() + localPoint.z() * w.y(),
        origin.z() + localPoint.x() * u.z() + localPoint.y() * v.z() + localPoint.z() * w.z());
}

Vector3Dd
_MgfBoundaryFaceEmitter::toMgfDirection(const Vector3Dd &localDirection) const {
    return Vector3Dd(
        localDirection.x() * u.x() + localDirection.y() * v.x() + localDirection.z() * w.x(),
        localDirection.x() * u.y() + localDirection.y() * v.y() + localDirection.z() * w.y(),
        localDirection.x() * u.z() + localDirection.y() * v.z() + localDirection.z() * w.z());
}

int
_MgfBoundaryFaceEmitter::emitFace(
    int numberOfVertices,
    const Vector3Dd *localPointsRef,
    const Vector3Dd *mgfNormalsRef,
    _MgfReaderState *stateRef) const
{
    char name[_MgfTessellationMath::MGF_PV_SIZE];
    char p[3][_MgfTessellationMath::MGF_PV_SIZE];
    char n[3][_MgfTessellationMath::MGF_PV_SIZE];

    if ( numberOfVertices < 3 || numberOfVertices > MAXIMUM_FACE_VERTICES ) {
        return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
    }

    // Entities "v _bvI =", "p x y z", "n x y z" and "f _bv0 _bv1 ..."
    ArrayList<String> vertexEntity;
    vertexEntity.add(_MgfEntity::name(_MgfEntity::VERTEX));
    vertexEntity.add("");
    vertexEntity.add("=");
    ArrayList<String> pointEntity;
    pointEntity.add(_MgfEntity::name(_MgfEntity::MGF_POINT));
    ArrayList<String> normalEntity;
    normalEntity.add(_MgfEntity::name(_MgfEntity::MGF_NORMAL));
    int i;
    for ( i = 0; i < 3; i++ ) {
        pointEntity.add("");
        normalEntity.add("");
    }
    ArrayList<String> faceEntity;
    faceEntity.ensureCapacity(numberOfVertices + 1);
    faceEntity.add(_MgfEntity::name(_MgfEntity::FACE));

    for ( i = 0; i < numberOfVertices; i++ ) {
        // The vertices of a reversed face are taken backwards
        int k = reversed ? numberOfVertices - 1 - i : i;
        snprintf(name, _MgfTessellationMath::MGF_PV_SIZE, "_bv%d", i);
        vertexEntity.set(1, name);
        int errorCode = _MgfEntityControl::mgfHandle(vertexEntity, stateRef);
        if ( errorCode != MgfError::MGF_OK ) {
            return errorCode;
        }

        Vector3Dd point = toMgfPoint(localPointsRef[k]);
        _MgfTessellationMath::formatFloat(p[0], _MgfTessellationMath::MGF_PV_SIZE, point.x());
        _MgfTessellationMath::formatFloat(p[1], _MgfTessellationMath::MGF_PV_SIZE, point.y());
        _MgfTessellationMath::formatFloat(p[2], _MgfTessellationMath::MGF_PV_SIZE, point.z());
        for ( int axis = 0; axis < 3; axis++ ) {
            pointEntity.set(axis + 1, p[axis]);
        }
        errorCode = _MgfEntityControl::mgfHandle(pointEntity, stateRef);
        if ( errorCode != MgfError::MGF_OK ) {
            return errorCode;
        }

        if ( mgfNormalsRef != NULL && !_MgfTessellationMath::isNull(mgfNormalsRef[k], 0.0) ) {
            double sign = reversed ? -1.0 : 1.0;
            _MgfTessellationMath::formatFloat(n[0], _MgfTessellationMath::MGF_PV_SIZE, sign * mgfNormalsRef[k].x());
            _MgfTessellationMath::formatFloat(n[1], _MgfTessellationMath::MGF_PV_SIZE, sign * mgfNormalsRef[k].y());
            _MgfTessellationMath::formatFloat(n[2], _MgfTessellationMath::MGF_PV_SIZE, sign * mgfNormalsRef[k].z());
            for ( int axis = 0; axis < 3; axis++ ) {
                normalEntity.set(axis + 1, n[axis]);
            }
            errorCode = _MgfEntityControl::mgfHandle(normalEntity, stateRef);
            if ( errorCode != MgfError::MGF_OK ) {
                return errorCode;
            }
        }
        faceEntity.add(name);
    }
    return _MgfEntityControl::mgfHandle(faceEntity, stateRef);
}

int
_MgfBoundaryFaceEmitter::faceVertices(
    PolyhedralBoundedSolid *solidRef,
    long faceIndex,
    Vector3Dd *localPointsRef,
    int maximumVertices)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace *faceRef = solidRef->getPolygonsList().get(faceIndex);
    if ( faceRef->getBoundariesList().size() != 1 ) {
        return -1;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge *startRef = faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
    /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge *heRef = startRef;
    int count = 0;
    do {
        if ( count >= maximumVertices ) {
            return -1;
        }
        localPointsRef[count++] = heRef->getStartingVertex()->getPosition();
        heRef = heRef->next();
    } while ( heRef != startRef );
    return count;
}

Vector3Dd
_MgfBoundaryFaceEmitter::polygonNormal(int numberOfVertices, const Vector3Dd *pointsRef) {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const Vector3Dd &a = pointsRef[i];
        const Vector3Dd &b = pointsRef[(i + 1) % numberOfVertices];
        x += (a.y() - b.y()) * (a.z() + b.z());
        y += (a.z() - b.z()) * (a.x() + b.x());
        z += (a.x() - b.x()) * (a.y() + b.y());
    }
    return Vector3Dd(x, y, z);
}

double
_MgfBoundaryFaceEmitter::emittedArea(
    PolyhedralBoundedSolid *solidRef,
    const _MgfSurfaceNormalModel &model,
    double epsilon)
{
    // C++ port note: the vertices of a face are on the heap, as their 24 KB
    // do not fit in the stack of a DOS program
    /// OWN: deleted in this function.
    Vector3Dd *points = new Vector3Dd[MAXIMUM_FACE_VERTICES];
    double area = 0.0;
    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        int numberOfVertices = faceVertices(solidRef, i, points, MAXIMUM_FACE_VERTICES);
        if ( numberOfVertices < 3 ) {
            continue;
        }
        Vector3Dd centroid(0.0, 0.0, 0.0);
        for ( int k = 0; k < numberOfVertices; k++ ) {
            centroid = centroid.add(points[k]);
        }
        centroid = centroid.multiply(1.0 / numberOfVertices);
        const Vector3Dd normal = polygonNormal(numberOfVertices, points);
        if ( model.selectsFace(centroid, normal, epsilon) ) {
            // Newell's normal is twice the area
            area += 0.5 * normal.length();
        }
    }
    delete[] points;
    return area;
}

int
_MgfBoundaryFaceEmitter::emitSolid(
    PolyhedralBoundedSolid *solidRef,
    const _MgfSurfaceNormalModel &model,
    _MgfReaderState *stateRef,
    double epsilon) const
{
    // C++ port note: the vertices and normals of a face are on the heap, as
    // their 48 KB do not fit in the stack of a DOS program
    /// OWN: deleted in this function.
    Vector3Dd *points = new Vector3Dd[MAXIMUM_FACE_VERTICES];
    /// OWN: deleted in this function.
    Vector3Dd *normals = new Vector3Dd[MAXIMUM_FACE_VERTICES];

    for ( long i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        int numberOfVertices = faceVertices(solidRef, i, points, MAXIMUM_FACE_VERTICES);
        if ( numberOfVertices < 3 ) {
            delete[] points;
            delete[] normals;
            return MgfError::MGF_ERROR_ILLEGAL_ARGUMENT_VAL;
        }

        Vector3Dd centroid(0.0, 0.0, 0.0);
        for ( int k = 0; k < numberOfVertices; k++ ) {
            centroid = centroid.add(points[k]);
        }
        centroid = centroid.multiply(1.0 / numberOfVertices);
        if ( !model.selectsFace(centroid, polygonNormal(numberOfVertices, points), epsilon) ) {
            continue;
        }

        /// BORROW: array `normals`; valid in this function; never deleted here.
        const Vector3Dd *faceNormalsRef = NULL;
        if ( model.hasVertexNormals() ) {
            for ( int k = 0; k < numberOfVertices; k++ ) {
                normals[k] = toMgfDirection(model.vertexNormal(points[k], epsilon));
            }
            faceNormalsRef = normals;
        }
        int errorCode = emitFace(numberOfVertices, points, faceNormalsRef, stateRef);
        if ( errorCode != MgfError::MGF_OK ) {
            delete[] points;
            delete[] normals;
            return errorCode;
        }
    }
    delete[] points;
    delete[] normals;
    return MgfError::MGF_OK;
}
