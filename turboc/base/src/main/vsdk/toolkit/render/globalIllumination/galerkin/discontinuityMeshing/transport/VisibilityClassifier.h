#ifndef __VISIBILITY_CLASSIFIER__
#define __VISIBILITY_CLASSIFIER__

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"

/**
The visibility class of a link from the shadow regions of its source
polygon on the receiver patch (doc/discontinuityMeshing.md, "Global pass"):
a receiver element without segments of that source lies in one region, the
one of its centroid: OCCLUDED in the umbra (the link carries nothing),
VISIBLE outside the penumbra (no shadow ray), PARTIAL otherwise. A receiver
still crossed by a segment of the source, a source that is not on a source
polygon of level 1, an unclassified pair, or a solve without the event
discontinuities give PARTIAL (visibility by shadow rays). The regions of a whole source
polygon hold for a source element that is a part of it. Immutable.
*/
class VisibilityClassifier {
  private:
    static const double RELATIVE_TOLERANCE;
    // Source level whose shadow regions are trusted (decision 15): the
    // primary sources. The higher levels are large reflectors, often
    // touched by their occluders, and use shadow rays
    static const int TRUSTED_LEVEL = 1;

    BOOLEAN withRegions;

  public:
    /** @param inWithRegions whether the discontinuity location computed shadow regions */
    explicit VisibilityClassifier(BOOLEAN inWithRegions);

    /// BORROW: `receiverRef`, `sourceRef`: valid during the call; never deleted here.
    ShadowRegions::Visibility classify(const TriangleElement *receiverRef, const TriangleElement *sourceRef) const;

    /**
    The visibility of the source polygon of the source patch from a point of
    the receiver patch, in the frame of the receiver, from its shadow
    regions: VISIBLE when no occluder casts a shadow of the source on the
    patch, PARTIAL on a region boundary, for an unclassified pair and for a
    source that is not a trusted primary source
    */
    /// BORROW: `receiverRef`, `sourceRef`: valid during the call; never deleted here.
    static ShadowRegions::Visibility classifyPoint(const PatchMesh *receiverRef, const PatchMesh *sourceRef, const Vector2Dd &point);
};

#endif
