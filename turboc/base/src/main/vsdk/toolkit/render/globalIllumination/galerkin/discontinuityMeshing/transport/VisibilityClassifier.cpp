#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

const double VisibilityClassifier::RELATIVE_TOLERANCE = 1.0e-7;

VisibilityClassifier::VisibilityClassifier(BOOLEAN inWithRegions):
    withRegions(inWithRegions)
{
}

ShadowRegions::Visibility
VisibilityClassifier::classify(const TriangleElement *receiverRef, const TriangleElement *sourceRef) const {
    if ( !withRegions ) {
        return ShadowRegions::PARTIAL;
    }
    const int sourcePolygon = sourceRef->getMesh()->getSourcePolygonIndex();
    if ( sourcePolygon < 0 || sourceRef->getMesh()->getSourceLevel() != TRUSTED_LEVEL ) {
        return ShadowRegions::PARTIAL;
    }
    /// BORROW: result of `DiscontinuityTable::getRegions`; valid in this function; never deleted
    /// here.
    const ShadowRegions *regionsRef = receiverRef->getMesh()->getDiscontinuities().getRegions(sourcePolygon);
    if ( regionsRef == NULL ) {
        // No occluder casts a shadow of the source on the patch
        return ShadowRegions::VISIBLE;
    }
    if ( receiverRef->hasSegmentsOf(sourcePolygon) ) {
        return ShadowRegions::PARTIAL;
    }
    return regionsRef->classify(receiverRef->getPlaneCentroid(), RELATIVE_TOLERANCE * receiverRef->getMesh()->getSize());
}

ShadowRegions::Visibility
VisibilityClassifier::classifyPoint(const PatchMesh *receiverRef, const PatchMesh *sourceRef, const Vector2Dd &point) {
    const int sourcePolygon = sourceRef->getSourcePolygonIndex();
    if ( sourcePolygon < 0 || sourceRef->getSourceLevel() != TRUSTED_LEVEL ) {
        return ShadowRegions::PARTIAL;
    }
    /// BORROW: result of `DiscontinuityTable::getRegions`; valid in this function; never deleted
    /// here.
    const ShadowRegions *regionsRef = receiverRef->getDiscontinuities().getRegions(sourcePolygon);
    if ( regionsRef == NULL ) {
        return ShadowRegions::VISIBLE;
    }
    return regionsRef->classify(point, RELATIVE_TOLERANCE * receiverRef->getSize());
}
