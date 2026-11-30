#include "java/lang/Math.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"

/**
Hierarchical element refinement.

References:
[HANR1991] Hanrahan, Pat. et al, "A rapid hierarchical radiosity algorithm", SIGGRAPH 1991
[SMIT1992] Smits, Brian. et al, "An importance-driven radiosity algorithm", SIGGRAPH 1992
*/


#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Hierarchy.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

/**
Refinement action 1: do nothing (link is accurate enough)
Special refinement action used to indicate that a link is admissible
*/
Link *
Hierarchy::dontRefineCallBack(
    Link *link,
    StochasticRadiosityElement * /*rcvtop*/,
    double * /*ur*/,
    double * /*vr*/,
    StochasticRadiosityElement * /*srctop*/,
    double * /*us*/,
    double * /*vs*/,
    const RenderOptions * /*renderOptions*/)
{
    // Doesn't do anything
    return link;
}

/**
Refinement action 2: subdivide the receiver using regular quadtree subdivision
*/
Link *
Hierarchy::subdivideReceiverCallBack(
    Link *link,
    StochasticRadiosityElement *rcvtop,
    double *ur,
    double *vr,
    StochasticRadiosityElement * /*srctop*/,
    double * /*us*/,
    double * /*vs*/,
    const RenderOptions *renderOptions)
{
    StochasticRadiosityElement *rcv = link->rcv;
    if ( rcv->isCluster() ) {
        rcv = ((StochasticRadiosityElement *)(rcv->childContainingElement(rcvtop)));
    } else {
        if ( !rcv->getRegularSubElements() ) {
            StochasticRadiosityElement::stchsRadElemRegSbdvdElem(rcv, renderOptions, VSDK::EPSILON);
        }
        rcv = StochasticRadiosityElement::stchsRadElemRegSubElemAPnt(rcv, ur, vr);
    }
    link->rcv = rcv;
    return link;
}

/**
Refinement action 3: subdivide the source using regular quadtree subdivision
*/
Link *
Hierarchy::subdivideSourceCallBack(
    Link *link,
    StochasticRadiosityElement * /*rcvtop*/,
    double * /*ur*/,
    double * /*vr*/,
    StochasticRadiosityElement *srcTop,
    double *us,
    double *vs,
    const RenderOptions *renderOptions)
{
    StochasticRadiosityElement *src = link->src;
    if ( src->isCluster() ) {
        src = ((StochasticRadiosityElement *)(src->childContainingElement(srcTop)));
    } else {
        if ( !src->getRegularSubElements() ) {
            StochasticRadiosityElement::stchsRadElemRegSbdvdElem(src, renderOptions, VSDK::EPSILON);
        }
        src = StochasticRadiosityElement::stchsRadElemRegSubElemAPnt(src, us, vs);
    }
    link->src = src;
    return link;
}

bool
Hierarchy::selfLink(const Link *link) {
    return (link->rcv == link->src);
}

/**
Cheap form factor estimate to drive hierarchical refinement
as in Hanrahan SIGGRAPH'91
*/
double
Hierarchy::formFactorEstimate(const StochasticRadiosityElement *rcv, const StochasticRadiosityElement *src) {
    Vector3Dd D;
    D = src->midPoint.subtract(rcv->midPoint);

    double d = D.length();
    double f = src->getArea() / (M_PI * d * d + src->getArea());
    double f2 = 2.0 * f;
    double c1 = rcv->isCluster() ? 1.0 /*0.25*/ : Math::abs(D.dotProduct(rcv->patch->normal)) / d;
    if ( c1 < f2 ) {
        c1 = f2;
    }
    double c2 = src->isCluster() ? 1.0 /*0.25*/ : Math::abs(D.dotProduct(src->patch->normal)) / d;
    if ( c2 < f2 ) {
        c2 = f2;
    }
    return ((double)(f * c1 * c2));
}

bool
Hierarchy::lowPowerLink(
    const Link *link,
    const Statistics *statistics,
    double epsilon)
{
    const StochasticRadiosityElement *rcv = link->rcv;
    const StochasticRadiosityElement *src = link->src;
    ColorRgb rhoSrcRad;
    double ff = formFactorEstimate(rcv, src);
    double threshold;
    double propagatedPower;

    // Compute receiver reflectance times source radiosity
    rhoSrcRad = ColorRgb(
        ((double)(M_PI)) * src->getRadiance()[0].getR(),
        ((double)(M_PI)) * src->getRadiance()[0].getG(),
        ((double)(M_PI)) * src->getRadiance()[0].getB());
    if ( !rcv->isCluster() ) {
        ColorRgbMutable Rd = McradP::topLvlStochRadElem(rcv->patch)->getRd();
        rhoSrcRad = ColorRgb(
            rhoSrcRad.getR() * Rd.getR(),
            rhoSrcRad.getG() * Rd.getG(),
            rhoSrcRad.getB() * Rd.getB());
    }

    threshold = ElementHierarchyState::activeState().epsilon * Math::max(
        statistics->radiance.maxSelfEmittedPower.getR(),
        Math::max(
            statistics->radiance.maxSelfEmittedPower.getG(),
            statistics->radiance.maxSelfEmittedPower.getB()));
    propagatedPower = rcv->getArea() * ff * Math::max(rhoSrcRad.getR(), Math::max(rhoSrcRad.getG(), rhoSrcRad.getB()));
    if ( StochasticRelaxation::activeState().importanceDriven ) {
        propagatedPower *= rcv->importance;
        if ( !rcv->isCluster() ) {
            propagatedPower *= StochasticRadiosityElement::stchsRadElemSclrRefl(rcv, epsilon);
        }
    }

    return (propagatedPower < threshold);
}

REFINE_ACTION
Hierarchy::subDivideLargest(const Link *link) {
    const StochasticRadiosityElement *rcv = link->rcv;
    const StochasticRadiosityElement *src = link->src;
    if ( rcv->getArea() < ElementHierarchyState::activeState().minimumArea && src->getArea() < ElementHierarchyState::activeState().minimumArea ) {
        return ((REFINE_ACTION)(Hierarchy::dontRefineCallBack));
    } else {
        return (rcv->getArea() > src->getArea()) ? Hierarchy::subdivideReceiverCallBack : Hierarchy::subdivideSourceCallBack;
    }
}

/**
Well known power-based refinement oracle ([HANR1992] Hanrahan'91, with importance
a la [SMIT1992] Smits'92 when importance-driven sampling is enabled)
*/
REFINE_ACTION
Hierarchy::powerOracle(const Link *link) {
    if ( selfLink(link) ) {
        return ((REFINE_ACTION)(Hierarchy::subdivideReceiverCallBack));
    } else if ( lowPowerLink(link, &Statistics::instance(), VSDK::EPSILON) ) {
        return ((REFINE_ACTION)(Hierarchy::dontRefineCallBack));
    } else {
        return subDivideLargest(link);
    }
}

/**
Constructs a toplevel link for given toplevel surface elements
rcvTop and srcTop: the result is a link between the toplevel
cluster containing the whole scene and itself if clustering is
enabled. If clustering is not enabled, a link between the
given toplevel surface elements is returned
*/
Link
Hierarchy::topLink(StochasticRadiosityElement *rcvTop, StochasticRadiosityElement *srcTop) {
    StochasticRadiosityElement *rcv;
    StochasticRadiosityElement *src;
    Link link = Link();

    if ( ElementHierarchyState::activeState().do_h_meshing
      && ElementHierarchyState::activeState().clustering != NO_CLUSTERING ) {
        src = rcv = ElementHierarchyState::activeState().topCluster;
    } else {
        src = srcTop;
        rcv = rcvTop;
    }

    link.rcv = rcv;
    link.src = src;

    return link;
}

/**
Refines a toplevel link (constructed with TopLink() above). The
returned Link structure contains pointers the admissible
elements and corresponding point coordinates for light transport.
rcvTop and srcTop are toplevel surface elements containing the
endpoint and origin respectively of a line along which light is to
be transported. (ur,vr) and (us,vs) are the uniform parameters of
the endpoint and origin on the toplevel surface elements on input.
They will be replaced by the point parameters on the admissible elements
after refinement
(ur,vr) are the coordinates of the point on the receiver patch,
(us,vs) coordinates of the point on the source patch
*/
Link *
Hierarchy::hierarchyRefine(
    Link *link,
    StochasticRadiosityElement *rcvTop,
    double *ur,
    double *vr,
    StochasticRadiosityElement *srcTop,
    double *us,
    double *vs,
    ORACLE evaluateLink,
    const RenderOptions *renderOptions)
{
    if ( !ElementHierarchyState::activeState().do_h_meshing ) {
        link->rcv = rcvTop;
        link->src = srcTop;
    } else {
        REFINE_ACTION action;
        while ( (action = evaluateLink(link)) != ((REFINE_ACTION)(Hierarchy::dontRefineCallBack)) ) {
            link = action(link, rcvTop, ur, vr, srcTop, us, vs, renderOptions);
        }
    }
    return link;
}

#endif
