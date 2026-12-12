#ifndef __VISIBILITY_CLASSIFIER__
#define __VISIBILITY_CLASSIFIER__

#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"

/**
The visibility class of a link from the shadow regions of its source
polygon on the receiver patch (doc/discontinuityMeshing.md, "Global pass"):
a receiver element without segments of that source lies in one region, the
one of its centroid: OCCLUDED in the umbra (the link carries nothing),
VISIBLE outside the penumbra (no shadow ray), PARTIAL otherwise. A receiver
still crossed by a segment of the source, a source that is not on a source
polygon, an unclassified pair, or a solve without the event discontinuities
give PARTIAL (visibility by shadow rays). The regions of a whole source
polygon hold for a source element that is a part of it. Immutable.
*/
class VisibilityClassifier {
  private:
    static constexpr double RELATIVE_TOLERANCE = 1.0e-7;

    bool withRegions;

  public:
    /** @param inWithRegions whether the discontinuity location computed shadow regions */
    explicit VisibilityClassifier(bool inWithRegions);

    ShadowRegions::Visibility classify(const TriangleElement *receiver, const TriangleElement *source) const;
};

#endif
