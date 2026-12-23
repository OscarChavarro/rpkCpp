#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

const double VisibilityClassifier::RELATIVE_TOLERANCE = 1.0e-7;

VisibilityClassifier::VisibilityClassifier(BOOLEAN inWithRegions):
    withRegions(inWithRegions)
{
}

ShadowRegions::Visibility
VisibilityClassifier::classify(const TriangleElement *receiver, const TriangleElement *source) const {
    if ( !withRegions ) {
        return ShadowRegions::PARTIAL;
    }
    const int sourcePolygon = source->getMesh()->getSourcePolygonIndex();
    if ( sourcePolygon < 0 || source->getMesh()->getSourceLevel() != TRUSTED_LEVEL ) {
        return ShadowRegions::PARTIAL;
    }
    const ShadowRegions *regions = receiver->getMesh()->getDiscontinuities().getRegions(sourcePolygon);
    if ( regions == NULL ) {
        // No occluder casts a shadow of the source on the patch
        return ShadowRegions::VISIBLE;
    }
    if ( receiver->hasSegmentsOf(sourcePolygon) ) {
        return ShadowRegions::PARTIAL;
    }
    return regions->classify(receiver->getPlaneCentroid(), RELATIVE_TOLERANCE * receiver->getMesh()->getSize());
}

ShadowRegions::Visibility
VisibilityClassifier::classifyPoint(const PatchMesh *receiver, const PatchMesh *source, const Vector2Dd &point) {
    const int sourcePolygon = source->getSourcePolygonIndex();
    if ( sourcePolygon < 0 || source->getSourceLevel() != TRUSTED_LEVEL ) {
        return ShadowRegions::PARTIAL;
    }
    const ShadowRegions *regions = receiver->getDiscontinuities().getRegions(sourcePolygon);
    if ( regions == NULL ) {
        return ShadowRegions::VISIBLE;
    }
    return regions->classify(point, RELATIVE_TOLERANCE * receiver->getSize());
}
