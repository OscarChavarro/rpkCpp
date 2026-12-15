#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

VisibilityClassifier::VisibilityClassifier(bool inWithRegions):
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
    if ( regions == nullptr ) {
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
    if ( regions == nullptr ) {
        return ShadowRegions::VISIBLE;
    }
    return regions->classify(point, RELATIVE_TOLERANCE * receiver->getSize());
}
