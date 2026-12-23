#ifndef __TRIANGLE_LINK__
#define __TRIANGLE_LINK__

#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"

class TriangleElement;

/**
A link of the global pass: the receiver element gathers radiance from the
source element through the form factor
F = 1 / A_r integral over the receiver of the point-to-source form factor
(visibility included), the coefficient of the constant basis. The minimum
and maximum of the point-to-source form factor over the cubature nodes of the
receiver estimate its variation for refinement; sampling does not provide a
guaranteed mathematical bound on the variation over the whole receiver
([LISC1993] equation 2). Its visibility class says whether the form
factor was computed with shadow rays (PARTIAL) or without (VISIBLE). Stored with the receiver, which owns it. Immutable.
*/
class TriangleLink {
  private:
    TriangleElement *receiver;
    TriangleElement *source;
    double formFactor;
    double minimumPointFormFactor;
    double maximumPointFormFactor;
    double unoccludedFormFactor;
    ShadowRegions::Visibility visibility;

  public:
    TriangleLink(
        TriangleElement *inReceiver,
        TriangleElement *inSource,
        double inFormFactor,
        double inMinimumPointFormFactor,
        double inMaximumPointFormFactor,
        double inUnoccludedFormFactor,
        ShadowRegions::Visibility inVisibilityQuery);

    TriangleElement *getReceiver() const;
    TriangleElement *getSource() const;
    double getFormFactor() const;
    double getMinimumPointFormFactor() const;
    double getMaximumPointFormFactor() const;
    ShadowRegions::Visibility getVisibility() const;

    /** The form factor without the shadow rays (equal to the form factor for a VISIBLE link) */
    double getUnoccludedFormFactor() const;

    /** The visible fraction of the link: form factor over unoccluded form factor */
    double getVisibleFraction() const;
};

#endif
