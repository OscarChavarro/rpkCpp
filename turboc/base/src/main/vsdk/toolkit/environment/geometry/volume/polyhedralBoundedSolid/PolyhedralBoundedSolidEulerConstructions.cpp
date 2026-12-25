#include <math.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

void PolyhedralBoundedSolidEulerConstructions::addArcToExistingFace(
    PolyhedralBoundedSolid* solidRef, int faceId, int vertexId, double cx,
    double cy, double radius, double height, double phi1, double phi2, int n)
{
    double x;
    double y;
    double angle;
    double inc;
    int prev;
    int i;
    int nextVertexId;

    angle = phi1 * M_PI / 180.0;
    inc = ((phi2 - phi1) / (n)) * M_PI / 180.0;
    prev = vertexId;
    for ( i = 0; i < n; i++ ) {
        angle += inc;
        // Snap trig values to 1e-10 grid so that equal angular positions on
        // two separately constructed circles always produce bit-identical
        // coordinates, preventing near-coincident vertices downstream.
        // std::floor(v + 0.5) mimics Java's Math.round.
        x = floor((cx + radius * cos(angle)) * 1.0e10 + 0.5) / 1.0e10;
        y = floor((cy + radius * sin(angle)) * 1.0e10 + 0.5) / 1.0e10;
        nextVertexId = solidRef->getMaxVertexId() + 1;
        PolyhedralBoundedSolidEulerOperators::smev(solidRef, faceId, prev,
            nextVertexId, Vector3Dd(x, y, height));
        prev = nextVertexId;
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, FALSE);
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidEulerConstructions::createCircularLamina(
    double cx, double cy, double rad, double h, int n)
{
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid;

    solid = new PolyhedralBoundedSolid();
    PolyhedralBoundedSolidEulerOperators::mvfs(solid,
        Vector3Dd(cx + rad, cy, h), 1, 1);
    addArcToExistingFace(solid, 1, 1, cx, cy, rad, h, 0,
        (n - 1) * 360.0 / n, n-1);
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, n, 1, 2);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, FALSE);
    return solid;
}

void PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFace(
    PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* faceRef,
    const Matrix4x4d& transformationMatrix)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* scanRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* vRef;
    Vector3Dd newPos;
    int i;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        lRef = faceRef->getBoundariesList().get(i);
        firstRef = lRef->getBoundaryStartHalfEdge();
        scanRef = firstRef->next();
        vRef = scanRef->getStartingVertex();
        newPos = transformationMatrix.multiply(vRef->getPosition());
        PolyhedralBoundedSolidEulerOperators::lmev(solidRef, scanRef, scanRef,
            solidRef->getMaxVertexId()+1, newPos);
        while ( scanRef != firstRef ) {
            vRef = scanRef->next()->getStartingVertex();
            newPos = transformationMatrix.multiply(vRef->getPosition());
            PolyhedralBoundedSolidEulerOperators::lmev(solidRef, scanRef->next(),
                scanRef->next(), solidRef->getMaxVertexId()+1, newPos);
            PolyhedralBoundedSolidEulerOperators::lmef(solidRef,
                scanRef->previous(), scanRef->next()->next(),
                solidRef->getMaxFaceId()+1);
            scanRef = (scanRef->next()->mirrorHalfEdge())->next();
        }
        PolyhedralBoundedSolidEulerOperators::lmef(solidRef, scanRef->previous(),
            scanRef->next()->next(), solidRef->getMaxFaceId()+1);
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, FALSE);
}

void PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
    PolyhedralBoundedSolid* solidRef, _PolyhedralBoundedSolidFace* faceRef,
    const Matrix4x4d& transformationMatrix)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* lRef;
    /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* scanRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* vRef;
    Vector3Dd newPos;
    ArrayList<int> newFaces;
    int i;
    int newFaceId;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        lRef = faceRef->getBoundariesList().get(i);
        firstRef = lRef->getBoundaryStartHalfEdge();
        scanRef = firstRef->next();
        vRef = scanRef->getStartingVertex();
        newPos = transformationMatrix.multiply(vRef->getPosition());
        PolyhedralBoundedSolidEulerOperators::lmev(solidRef, scanRef, scanRef,
            solidRef->getMaxVertexId()+1, newPos);
        while ( scanRef != firstRef ) {
            vRef = scanRef->next()->getStartingVertex();
            newPos = transformationMatrix.multiply(vRef->getPosition());
            PolyhedralBoundedSolidEulerOperators::lmev(solidRef, scanRef->next(),
                scanRef->next(), solidRef->getMaxVertexId()+1, newPos);
            newFaceId = solidRef->getMaxFaceId()+1;
            PolyhedralBoundedSolidEulerOperators::lmef(solidRef,
                scanRef->previous(), scanRef->next()->next(), newFaceId);
            newFaces.add(newFaceId);
            scanRef = (scanRef->next()->mirrorHalfEdge())->next();
        }
        newFaceId = solidRef->getMaxFaceId()+1;
        PolyhedralBoundedSolidEulerOperators::lmef(solidRef, scanRef->previous(),
            scanRef->next()->next(), newFaceId);
        newFaces.add(newFaceId);
    }

    /// BORROW: result of `PolyhedralBoundedSolid::findFace`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidFace* newFaceRef;
    for ( i = 0; i < newFaces.size(); i++ ) {
        newFaceId = newFaces.get(i);
        newFaceRef = solidRef->findFace(newFaceId);
        if ( newFaceRef == NULL ) {
            Logger::reportMessage("PolyhedralBoundedSolidEulerConstructions",
                Logger::WARNING, "translationalSweepExtrudeFacePlanar",
                "Swept face not found, planarity check skipped.");
            continue;
        }
        if ( !PolyhedralBoundedSolidGeometricValidator::validateFaceIsPlanar(
                 newFaceRef) ) {
            scanRef = newFaceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge();
            newFaceId = solidRef->getMaxFaceId()+1;
            PolyhedralBoundedSolidEulerOperators::lmef(solidRef, scanRef->next(),
                scanRef->previous(), newFaceId);
        }
    }

    newFaces.clear();

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, FALSE);
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(
    const ArrayList<Vector3Dd>& outline, double height)
{
    const int count = (int)(outline.size());
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    Matrix4x4d sweep;
    int i;

    PolyhedralBoundedSolidEulerOperators::mvfs(solid, outline.get(0), 1, 1);
    for ( i = 1; i < count; i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(solid, 1, i, i + 1, outline.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, count, 1, 2);
    sweep = sweep.translation(0.0, 0.0, height);
    translationalSweepExtrudeFacePlanar(solid, solid->findFace(1), sweep);
    return solid;
}
