#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"

TriangleLink::TriangleLink(
    TriangleElement *inReceiverRef,
    TriangleElement *inSourceRef,
    double inFormFactor,
    double inMinimumPointFormFactor,
    double inMaximumPointFormFactor,
    double inUnoccludedFormFactor,
    ShadowRegions::Visibility inVisibilityQuery):
    receiverRef(inReceiverRef),
    sourceRef(inSourceRef),
    formFactor(inFormFactor),
    minimumPointFormFactor(inMinimumPointFormFactor),
    maximumPointFormFactor(inMaximumPointFormFactor),
    unoccludedFormFactor(inUnoccludedFormFactor),
    visibility(inVisibilityQuery)
{
}

TriangleElement *
TriangleLink::getReceiver() const {
    return receiverRef;
}

TriangleElement *
TriangleLink::getSource() const {
    return sourceRef;
}

double
TriangleLink::getFormFactor() const {
    return formFactor;
}

double
TriangleLink::getMinimumPointFormFactor() const {
    return minimumPointFormFactor;
}

double
TriangleLink::getMaximumPointFormFactor() const {
    return maximumPointFormFactor;
}

ShadowRegions::Visibility
TriangleLink::getVisibility() const {
    return visibility;
}

double
TriangleLink::getUnoccludedFormFactor() const {
    return unoccludedFormFactor;
}

double
TriangleLink::getVisibleFraction() const {
    if ( unoccludedFormFactor <= 0.0 ) {
        return 0.0;
    }
    const double fraction = formFactor / unoccludedFormFactor;
    return fraction > 1.0 ? 1.0 : fraction;
}
