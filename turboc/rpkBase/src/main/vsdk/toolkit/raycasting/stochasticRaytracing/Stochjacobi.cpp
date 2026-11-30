#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
/**
Generic stochastic Jacobi iteration (local lines)
TODO: combined radiance / importance propagation
TODO: hierarchical refinement for importance propagation
TODO: re-incorporate the rejection sampling technique for
sampling positions on shooters with higher order radiosity approximation
(lower variance)
TODO: lines and line bundles.
*/

#include <stdlib.h>

#include "java/lang/System.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Stochjacobi.h"

#ifdef RAYTRACING_ENABLED

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Hierarchy.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Ccr.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Localline.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRelaxation.h"

StochasticJacobi::GetRadianceCallback StochasticJacobi::getRadianceCallback = NULL;
StochasticJacobi::GetImportanceCallback StochasticJacobi::getImportanceCallback = NULL;
StochasticJacobi::UpdateCallback StochasticJacobi::reflectCallback = NULL;
int StochasticJacobi::useControlVariate = 0; // If uses a constant control variate
int StochasticJacobi::numberOfRaysToShoot = 0; // Number of rays to shoot in the iteration
double StochasticJacobi::sumOfProbabilities = 0.0; // Sum of un-normalised sampling "probabilities"

void
StochasticJacobi::stochasticJacobiInitGlobals(
    int numberOfRays,
    GetRadianceCallback getRadianceCallBack,
    GetImportanceCallback getImportanceCallBack,
    UpdateCallback updateCallBack)
{
    numberOfRaysToShoot = numberOfRays;
    getRadianceCallback = getRadianceCallBack;
    getImportanceCallback = getImportanceCallBack;
    reflectCallback = updateCallBack;
    // Only use control variates for propagating radiance, not for importance
    useControlVariate = (StochasticRelaxation::activeState().constantControlVariate && getRadianceCallBack);

    if ( getRadianceCallback ) {
        StochasticRelaxation::activeState().prevTracedRays = StochasticRelaxation::activeState().tracedRays;
    }
    if ( getImportanceCallback ) {
        StochasticRelaxation::activeState().prevImportanceTracedRays = StochasticRelaxation::activeState().importanceTracedRays;
    }
}

void
StochasticJacobi::stochasticJacobiPrintMessage(long nr_rays) {
    System::err.printf("%s-directional ",
            StochasticRelaxation::activeState().bidirectionalTransfers ? "Bi" : "Uni");
    if ( getRadianceCallback && getImportanceCallback ) {
        System::err.printf("combined ");
    }
    if ( getRadianceCallback ) {
        System::err.printf("%s radiance ",
                StochasticRelaxation::activeState().importanceDriven ? "importance-driven " : "");
    }
    if ( getRadianceCallback && getImportanceCallback ) {
        System::err.printf("and ");
    }
    if ( getImportanceCallback ) {
        System::err.printf("%s importance ",
                StochasticRelaxation::activeState().radianceDriven ? "radiance-driven " : "");
    }
    System::err.printf("propagation");
    if ( useControlVariate ) {
        System::err.printf("using a constant control variate ");
    }
    System::err.printf("(%ld rays):\n", nr_rays);
}

/**
Compute (un-normalised) stochasticJacobiProbability of shooting a ray from elem
*/
double
StochasticJacobi::stochasticJacobiProbability(const StochasticRadiosityElement *elem, double epsilon) {
    double prob = 0.0;

    if ( getRadianceCallback ) {
        // Probability proportional to power to be propagated
        ColorRgb radiance = ColorRgb(getRadianceCallback(elem)[0]);
        if ( StochasticRelaxation::activeState().constantControlVariate ) {
            radiance = ColorRgb(
                radiance.getR() - StochasticRelaxation::activeState().controlRadiance.getR(),
                radiance.getG() - StochasticRelaxation::activeState().controlRadiance.getG(),
                radiance.getB() - StochasticRelaxation::activeState().controlRadiance.getB());
        }
        prob = elem->getArea() * (Math::abs(radiance.getR()) + Math::abs(radiance.getG()) + Math::abs(radiance.getB()));
        if ( StochasticRelaxation::activeState().importanceDriven ) {
            // Weight with received importance
            double w = elem->importance - elem->sourceImportance;
            prob *= ((w > 0.0) ? w : 0.0);
        }
    }

    if ( getImportanceCallback && StochasticRelaxation::activeState().importanceDriven ) {
        double prob2 = elem->getArea() * Math::abs(getImportanceCallback(elem)) *
                StochasticRadiosityElement::stchsRadElemSclrRefl(elem, epsilon);

        if ( StochasticRelaxation::activeState().radianceDriven ) {
            // Received-radiance weighted importance transport
            ColorRgb receivedRadiance = ColorRgb(
                elem->getRadiance()[0].getR() - elem->sourceRad.getR(),
                elem->getRadiance()[0].getG() - elem->sourceRad.getG(),
                elem->getRadiance()[0].getB() - elem->sourceRad.getB());
            prob2 *= (Math::abs(receivedRadiance.getR()) + Math::abs(receivedRadiance.getG()) + Math::abs(receivedRadiance.getB()));
        }

        // Equal weight to importance and radiance propagation for constant approximation,
        // but higher weight to radiance for higher order approximations. Still OK
        // if only propagating importance
        prob = prob * StochasticRadiosityBasisState::activeState().approxDesc[StochasticRelaxation::activeState().approximationOrderType].basis_size + prob2;
    }

    return prob;
}

/**
clear accumulators of all kinds of sample weights and contributions
*/
void
StochasticJacobi::stchsJacElemClearAccums(StochasticRadiosityElement *elem) {
    if ( getRadianceCallback ) {
        Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);
    }
    if ( getImportanceCallback ) {
        elem->receivedImportance = 0.0;
    }
}

/**
Clears received radiance and importance and accumulates the un-normalized
sampling probabilities at leaf elements
*/
void
StochasticJacobi::stochasticJacobiElementSetup(Element *element) {
    StochasticRadiosityElement *stochasticRadiosityElement = ((StochasticRadiosityElement *)(element));

    if ( stochasticRadiosityElement == NULL ) {
        return;
    }

    stochasticRadiosityElement->samplingProbability = 0.0;
    if ( !stochasticRadiosityElement->traverseAllChildren(stochasticJacobiElementSetup) ) {
        // Elem is a leaf element. We need to compute the sum of the un-normalized
        // sampling "probabilities" at the leaf elements
        stochasticRadiosityElement->samplingProbability = ((double)(stochasticJacobiProbability(stochasticRadiosityElement, Numeric::EPSILON)));
        sumOfProbabilities += stochasticRadiosityElement->samplingProbability;
    }
    if ( stochasticRadiosityElement->getParent() ) {
        // The probability of sampling a non-leaf element is the sum of the
        // probabilities of sampling the sub-elements
        ((StochasticRadiosityElement *)(stochasticRadiosityElement->getParent()))->samplingProbability += stochasticRadiosityElement->samplingProbability;
    }

    stchsJacElemClearAccums(stochasticRadiosityElement);
}

/**
Returns true if success, that is: sum of sampling probabilities is nonzero
*/
bool
StochasticJacobi::stochasticJacobiSetup(const ArrayList<Patch *> *scenePatches, double epsilon) {
    // Determine constant control radiosity if required
    StochasticRelaxation::activeState().controlRadiance = ColorRgb(0.0, 0.0, 0.0);
    if ( useControlVariate ) {
        StochasticRelaxation::activeState().controlRadiance = Ccr::determineControlRadiosity(
            getRadianceCallback, NULL, scenePatches, StochasticRelaxation::activeState().toneMapOptions->getColorSpace());
    }

    sumOfProbabilities = 0.0;
    stochasticJacobiElementSetup(ElementHierarchyState::activeState().topCluster);

    if ( sumOfProbabilities < epsilon * epsilon ) {
        Logger::reportMessage("Stochjacobi", Logger::WARNING, "Iteration", "No sources");
        return false;
    }
    return true;
}

/**
Returns radiance to be propagated from the given location of the element
*/
ColorRgbMutable
StochasticJacobi::stchsJacGetSrcRadn(const StochasticRadiosityElement *src, double us, double vs) {
    const ColorRgbMutable *srcRad = getRadianceCallback(src);
    return Basismcrad::colorAtUv(src->basis, srcRad, us, vs);
}

void
StochasticJacobi::stchsJacPropRadnTSurf(
    StochasticRadiosityElement *rcv,
    double ur,
    double vr,
    ColorRgbMutable rayPower,
    const StochasticRadiosityElement * /*src*/,
    double fraction,
    double /*weight*/)
{
    for ( int i = 0; i < rcv->basis->size; i++ ) {
        double dual = rcv->basis->dualFunction[i](ur, vr) / rcv->getArea();
        double w = dual * fraction / ((double)(numberOfRaysToShoot));
        rcv->getReceivedRadiance()[i].addScaled(rcv->getReceivedRadiance()[i], ((double)(w)), rayPower);
    }
}

void
StochasticJacobi::stchsJacPropRadnTClustIstrp(
    StochasticRadiosityElement *cluster,
    ColorRgbMutable rayPower,
    const StochasticRadiosityElement * /*src*/,
    double fraction,
    double /*weight*/)
{
    double w = fraction / cluster->getArea() / ((double)(numberOfRaysToShoot));
    cluster->getReceivedRadiance()[0].addScaled(cluster->getReceivedRadiance()[0], ((double)(w)), rayPower);
}

/**
Note: Not considering the MAX_HIERARCHY_DEPTH limit.
*/
void
StochasticJacobi::stchsJacPropRadnClustRec(
    StochasticRadiosityElement *currentElement,
    ColorRgbMutable rayPower,
    Ray *ray,
    double dir,
    double projectedArea,
    double fraction)
{
    if ( currentElement != NULL && !currentElement->isCluster() ) {
        // Trivial case
        double c = -dir * currentElement->patch->normal.dotProduct(ray->getDirection());
        if ( c > 0.0 ) {
            double aFraction = fraction * (c * currentElement->getArea() / projectedArea);
            double w = aFraction / currentElement->getArea() / ((double)(numberOfRaysToShoot));
            currentElement->getReceivedRadiance()[0].addScaled(currentElement->getReceivedRadiance()[0], ((double)(w)), rayPower);
        }
    } else {
        // Recursive case
        for ( int i = 0; currentElement != NULL && currentElement->getIrregularSubElements() != NULL && i < currentElement->getIrregularSubElements()->size(); i++ ) {
            stchsJacPropRadnClustRec(
                ((StochasticRadiosityElement *)(currentElement->getIrregularSubElements()->get(i))),
                rayPower,
                ray,
                dir,
                projectedArea,
                fraction);
        }
    }
}

void
StochasticJacobi::stchsJacPropRadnTClustOrntd(
    StochasticRadiosityElement *cluster,
    ColorRgbMutable rayPower,
    Ray *ray,
    double dir,
    const StochasticRadiosityElement * /*src*/,
    double projectedArea,
    double fraction,
    double /*weight*/)
{
    stchsJacPropRadnClustRec(cluster, rayPower, ray, dir, projectedArea, fraction);
}

/**
Note: Not considering the MAX_HIERARCHY_DEPTH limit.
*/
void
StochasticJacobi::stchsJacRecvPrjctAreaRec(
    const StochasticRadiosityElement *currentElement,
    Ray *ray,
    double dir,
    double *area)
{
    if ( currentElement != NULL && !currentElement->isCluster() ) {
        // Trivial case
        double c = -dir * currentElement->patch->normal.dotProduct(ray->getDirection());
        if ( c > 0.0 ) {
            *area += c * currentElement->getArea();
        }
    } else {
        // Recursive case
        for ( int i = 0; currentElement != NULL && currentElement->getIrregularSubElements() != NULL &&
                 i < currentElement->getIrregularSubElements()->size(); i++ ) {
            stchsJacRecvPrjctAreaRec(
                ((StochasticRadiosityElement *)(currentElement->getIrregularSubElements()->get(i))),
                ray,
                dir,
                area);
        }
    }
}

double
StochasticJacobi::stchsJacRecvPrjctArea(const StochasticRadiosityElement *cluster, Ray *ray, double dir) {
    double area = 0.0;
    stchsJacRecvPrjctAreaRec(cluster, ray, dir, &area);
    return area;
}

/**
Transfer radiance from src to rcv.
src_prob = un-normalised src birth stochasticJacobiProbability / src area
rcv_prob = un-normalised rcv birth stochasticJacobiProbability / rcv area for bidirectional transfers
      or = 0 for unidirectional transfers
score is weighted with sumOfProbabilities / numberOfRaysToShoot.
ray->dir and dir are used in order to determine projected cluster area
and cosine of incident direction of cluster surface elements when
the receiver is a cluster
*/
void
StochasticJacobi::stchsJacPropRadn(
    const StochasticRadiosityElement *src,
    double us,
    double vs,
    StochasticRadiosityElement *rcv,
    double ur,
    double vr,
    double src_prob,
    double rcv_prob,
    Ray *ray,
    double dir,
    double epsilon)
{
    ColorRgbMutable radiance;
    ColorRgbMutable rayPower;
    double area;
    double weight = sumOfProbabilities / src_prob; // src area / normalised src prob
    double fraction = src_prob / (src_prob + rcv_prob); // 1 for uni-directional transfers

    if ( src_prob < epsilon * epsilon /* this should never happen */
         || fraction < epsilon ) {
        // Reverse transfer from a black surface
        return;
    }

    radiance = stchsJacGetSrcRadn(src, us, vs);
    if ( StochasticRelaxation::activeState().constantControlVariate ) {
        radiance = ColorRgbMutable(
            radiance.getR() - StochasticRelaxation::activeState().controlRadiance.getR(),
            radiance.getG() - StochasticRelaxation::activeState().controlRadiance.getG(),
            radiance.getB() - StochasticRelaxation::activeState().controlRadiance.getB());
    }
    rayPower.scaledCopy(((double)(weight)), radiance);

    if ( !rcv->isCluster() ) {
        stchsJacPropRadnTSurf(rcv, ur, vr, rayPower, src, fraction, weight);
    } else {
        switch ( ElementHierarchyState::activeState().clustering ) {
            case NO_CLUSTERING:
                Logger::reportMessage("Stochjacobi", Logger::FATAL_ERROR, "Propagate", "Hierarchy::hierarchyRefine() returns cluster although clustering is disabled.\n");
                return;

            case ISOTROPIC_CLUSTERING:
                stchsJacPropRadnTClustIstrp(rcv, rayPower, src, fraction, weight);
                break;
            case ORIENTED_CLUSTERING:
                area = stchsJacRecvPrjctArea(rcv, ray, dir);
                if ( area > epsilon ) {
                    stchsJacPropRadnTClustOrntd(rcv, rayPower, ray, dir, src, area, fraction,
                                                                       weight);
                }
                break;
            default:
                Logger::reportMessage("Stochjacobi", Logger::FATAL_ERROR, "Propagate", LoggerFormat::format("Invalid clustering mode %d\n", ((int)(ElementHierarchyState::activeState().clustering))));
        }
    }
}

/**
Idem but for importance
*/
void
StochasticJacobi::stchsJacPropImp(
    const StochasticRadiosityElement *src,
    double /*us*/,
    double /*vs*/,
    StochasticRadiosityElement *rcv,
    double /*ur*/,
    double /*vr*/,
    double src_prob,
    double rcv_prob,
    const Ray * /*ray*/,
    double /*dir*/,
    double epsilon)
{
    double w = sumOfProbabilities / (src_prob + rcv_prob) / rcv->getArea() / ((double)(numberOfRaysToShoot));
    rcv->receivedImportance += ((double)(w * StochasticRadiosityElement::stchsRadElemSclrRefl(src, epsilon) * getImportanceCallback(src)));

    if ( ElementHierarchyState::activeState().do_h_meshing ||
         ElementHierarchyState::activeState().clustering != NO_CLUSTERING ) {
        Logger::reportMessage("Stochjacobi", Logger::FATAL_ERROR, "Propagate", "Importance propagation not implemented in combination with hierarchical refinement");
    }
}

/**
Src is the leaf element containing the point from which to propagate
radiance on P. P and Q are toplevel surface elements. Transfer
is from P to Q
*/
void
StochasticJacobi::stchsJacRfnAPropRadn(
    const StochasticRadiosityElement *src,
    double us,
    double vs,
    StochasticRadiosityElement *P,
    double up,
    double vp,
    StochasticRadiosityElement *Q,
    double uq,
    double vq,
    double src_prob,
    double rcv_prob,
    Ray *ray,
    double dir,
    const RenderOptions *renderOptions,
    double epsilon)
{
    Link link = Link();
    link = Hierarchy::topLink(Q, P);
    Hierarchy::hierarchyRefine(&link, Q, &uq, &vq, P, &up, &vp, ElementHierarchyState::activeState().oracle, renderOptions);
    // Propagate from the leaf element src to the admissible receiver element containing/contained by Q
    stchsJacPropRadn(src, us, vs, link.rcv, uq, vq, src_prob, rcv_prob, ray, dir, epsilon);
}

void
StochasticJacobi::stchsJacRfnAPropImp(
    const StochasticRadiosityElement *P,
    double up,
    double vp,
    StochasticRadiosityElement *Q,
    double uq,
    double vq,
    double src_prob,
    double rcv_prob,
    const Ray *ray,
    double dir,
    double epsilon)
{
    // No refinement (yet) for importance: propagate between toplevel surfaces
    stchsJacPropImp(P, up, vp, Q, uq, vq, src_prob, rcv_prob, ray, dir, epsilon);
}

/**
Ray is a ray connecting the positions with given (u,v) parameters
on the toplevel surface element P to Q. This routine refines the
imaginary interaction between these elements and performs
radiance or importance transfer along the ray, taking into account
bi-directionality if requested
*/
void
StochasticJacobi::stchsJacRfnAProp(
    StochasticRadiosityElement *P,
    double up,
    double vp,
    StochasticRadiosityElement *Q,
    double uq,
    double vq,
    Ray *ray,
    const RenderOptions *renderOptions,
    double epsilon)
{
    double src_prob;
    double us = up;
    double vs = vp;
    const StochasticRadiosityElement *src = StochasticRadiosityElement::stchsRadElemRegLeafElemAPnt(P, &us, &vs);
    src_prob = ((double)(src->samplingProbability)) / ((double)(src->getArea()));
    if ( StochasticRelaxation::activeState().bidirectionalTransfers ) {
        double rcv_prob;
        double ur = uq;
        double vr = vq;
        const StochasticRadiosityElement *rcv = StochasticRadiosityElement::stchsRadElemRegLeafElemAPnt(Q, &ur, &vr);
        rcv_prob = ((double)(rcv->samplingProbability)) / ((double)(rcv->getArea()));

        if ( getRadianceCallback ) {
            stchsJacRfnAPropRadn(src, us, vs, P, up, vp, Q, uq, vq, src_prob, rcv_prob, ray, +1, renderOptions, epsilon);
            stchsJacRfnAPropRadn(rcv, ur, vr, Q, uq, vq, P, up, vp, rcv_prob, src_prob, ray, -1, renderOptions, epsilon);
        }
        if ( getImportanceCallback ) {
            stchsJacRfnAPropImp(P, up, vp, Q, uq, vq, src_prob, rcv_prob, ray, +1, epsilon);
            stchsJacRfnAPropImp(Q, uq, vq, P, up, vp, rcv_prob, src_prob, ray, -1, epsilon);
        }
    } else {
        if ( getRadianceCallback ) {
            stchsJacRfnAPropRadn(src, us, vs, P, up, vp, Q, uq, vq, src_prob, 0.0, ray, +1, renderOptions, epsilon);
        }
        if ( getImportanceCallback ) {
            stchsJacRfnAPropImp(P, up, vp, Q, uq, vq, src_prob, 0.0, ray, +1, epsilon);
        }
    }
}

double *
StochasticJacobi::stochasticJacobiNextSample(
    StochasticRadiosityElement *elem,
    int nMostSignificantBit,
    NiederreiterIndex mostSignificantBit1,
    NiederreiterIndex rMostSignificantBit2,
    double *zeta)
{
    NiederreiterIndex *xi;
    NiederreiterIndex u;
    NiederreiterIndex v;
    // Use different ray index for propagating importance and radiance
    NiederreiterIndex *ray_index = getRadianceCallback ? &elem->rayIndex : &elem->importanceRayIndex;

    xi = Niederreiter::NextNiedInRange(ray_index, +1, nMostSignificantBit, mostSignificantBit1, rMostSignificantBit2);

    (*ray_index)++;
    u = (xi[0] & ~3) | 1; // Avoid positions on sub-element boundaries
    v = (xi[1] & ~3) | 1;
    if ( elem->numberOfVertices == 3 ) {
        Niederreiter::foldSample(&u, &v);
    }
    zeta[0] = ((double)(u)) * RECIP;
    zeta[1] = ((double)(v)) * RECIP;
    zeta[2] = ((double)(xi[2])) * RECIP;
    zeta[3] = ((double)(xi[3])) * RECIP;
    return zeta;
}

/**
Determines uniform (u,v) parameters of hit point on hit patch
*/
void
StochasticJacobi::stchsJacUnfrmHitCrdnt(const RpkRayHit *hit, double *uHit, double *vHit, double epsilon) {
    if ( hit->getFlags() & UV ) {
        // (u,v) coordinates obtained as side result of intersection test
        *uHit = hit->getUv().x;
        *vHit = hit->getUv().y;
        if ( hit->getPatch()->jacobian ) {
            hit->getPatch()->biLinearToUniform(uHit, vHit);
        }
    } else {
        Vector3Dd position = hit->getPoint();
        hit->getPatch()->uniformUv(&position, uHit, vHit);
    }

    // Clip uv coordinates to lay strictly inside the hit patch
    if ( *uHit < epsilon ) {
        *uHit = epsilon;
    }
    if ( *vHit < epsilon ) {
        *vHit = epsilon;
    }
    if ( *uHit > 1.0 - epsilon ) {
        *uHit = 1.0 - epsilon;
    }
    if ( *vHit > 1.0 - epsilon ) {
        *vHit = 1.0 - epsilon;
    }
}

/**
Traces a local line from 'src' and propagates radiance and/or importance from P to
hit patch (and back for bidirectional transfers)
*/
void
StochasticJacobi::stochasticJacobiElementShootRay(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    StochasticRadiosityElement *src,
    int nMostSignificantBit,
    NiederreiterIndex mostSignificantBit1,
    NiederreiterIndex rMostSignificantBit2,
    const RenderOptions *renderOptions,
    double epsilon)
{
    if ( getRadianceCallback != NULL ) {
        StochasticRelaxation::activeState().tracedRays++;
    }

    if ( getImportanceCallback != NULL ) {
        StochasticRelaxation::activeState().importanceTracedRays++;
    }

    double zeta[4];
    Ray ray = Localline::mcrGenerateLocalLine(src->patch,
                               stochasticJacobiNextSample(src, nMostSignificantBit, mostSignificantBit1, rMostSignificantBit2, zeta),
                               epsilon);

    RpkRayHit hitStore;
    const RpkRayHit *hit = Localline::mcrShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, src->patch, &ray, &hitStore, epsilon);

    if ( hit ) {
        double uHit = 0.0;
        double vHit = 0.0;
        stchsJacUnfrmHitCrdnt(hit, &uHit, &vHit, epsilon);
        stchsJacRfnAProp(McradP::topLvlStochRadElem(src->patch), zeta[0], zeta[1],
                                           McradP::topLvlStochRadElem(hit->getPatch()), uHit, vHit, &ray, renderOptions, epsilon);
    } else {
        StochasticRelaxation::activeState().numberOfMisses++;
    }
}

void
StochasticJacobi::stchsJacInitPushRayIndx(Element *element) {
    StochasticRadiosityElement *stochasticRadiosityElement = ((StochasticRadiosityElement *)(element));

    if ( stochasticRadiosityElement == NULL ) {
        return;
    }
    stochasticRadiosityElement->rayIndex = ((StochasticRadiosityElement *)(stochasticRadiosityElement->getParent()))->rayIndex;
    stochasticRadiosityElement->importanceRayIndex = ((StochasticRadiosityElement *)(stochasticRadiosityElement->getParent()))->importanceRayIndex;
    stochasticRadiosityElement->traverseAllChildren(stchsJacInitPushRayIndx);
}

/**
Determines nr of rays to shoot from element and shoots this number of rays
*/
void
StochasticJacobi::stchsJacElemShtRays(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    StochasticRadiosityElement *element,
    int raysThisElem,
    const RenderOptions *renderOptions,
    double epsilon)
{
    int sampleRange; // Determines a range in which to generate a sample
    NiederreiterIndex mostSignificantBit1; // See monteCarloRadiosityElementRange() and NextSample()
    NiederreiterIndex rMostSignificantBit2;

    // Sample number range for 4D Niederreiter sequence
    StochasticRadiosityElement::stochasticRadiosityElementRange(element, &sampleRange, &mostSignificantBit1, &rMostSignificantBit2);

    // Shoot the rays
    for ( int i = 0; i < raysThisElem; i++ ) {
        stochasticJacobiElementShootRay(sceneQuery, sceneWorldSceneQueryWorkspace, element, sampleRange, mostSignificantBit1, rMostSignificantBit2, renderOptions, epsilon);
    }

    if ( element != NULL && !element->isLeaf() ) {
        // Source got subdivided while shooting the rays
        element->traverseAllChildren(stchsJacInitPushRayIndx);
    }
}

void
StochasticJacobi::stchsJacShtRaysRec(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    StochasticRadiosityElement *element,
    double rnd,
    long *rayCount,
    double *cumulative,
    RenderOptions *renderOptions,
    double epsilon) {
    if ( element->getRegularSubElements() == NULL ) {
        // Trivial case
        double p = element->samplingProbability / sumOfProbabilities;
        long rays_this_leaf =
                ((long)(Math::floor((*cumulative + p) * ((double)(numberOfRaysToShoot)) + rnd))) - *rayCount;

        if ( rays_this_leaf > 0 ) {
            stchsJacElemShtRays(sceneQuery, sceneWorldSceneQueryWorkspace, element, ((int)(rays_this_leaf)), renderOptions, epsilon);
        }

        *cumulative += p;
        *rayCount += rays_this_leaf;
    } else {
        // Recursive case
        for ( int i = 0; i < 4; i++ ) {
            stchsJacShtRaysRec(
                sceneQuery,
                sceneWorldSceneQueryWorkspace,
                ((StochasticRadiosityElement *)(element->getRegularSubElements()[i])),
                rnd,
                rayCount,
                cumulative,
                renderOptions,
                epsilon);
        }
    }
}

/**
Fire off rays from the leaf elements, propagate radiance/importance
*/
void
StochasticJacobi::stochasticJacobiShootRays(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    const ArrayList<Patch *> *scenePatches,
    RenderOptions *renderOptions,
    double epsilon)
{
    double rnd = drand48();
    long rayCount = 0;
    double cumulative = 0.0;

    // Loop over all leaf elements in the element hierarchy
    for ( int i = 0; scenePatches != NULL && i < scenePatches->size(); i++ ) {
        stchsJacShtRaysRec(
            sceneQuery,
            sceneWorldSceneQueryWorkspace,
            McradP::topLvlStochRadElem(scenePatches->get(i)),
            rnd,
            &rayCount,
            &cumulative,
            renderOptions,
            epsilon);
    }

    System::err.printf("\n");
}

/**
Converts received radiance and importance at a leaf element into a new
approximation of total and un-shot radiance and importance
*/
void
StochasticJacobi::stochasticJacobiUpdateElement(StochasticRadiosityElement *elem) {
    if ( getRadianceCallback ) {
        if ( useControlVariate ) {
            // Add constant radiosity contribution to received flux
            elem->getReceivedRadiance()[0] = ColorRgbMutable(
                elem->getReceivedRadiance()[0].getR() + StochasticRelaxation::activeState().controlRadiance.getR(),
                elem->getReceivedRadiance()[0].getG() + StochasticRelaxation::activeState().controlRadiance.getG(),
                elem->getReceivedRadiance()[0].getB() + StochasticRelaxation::activeState().controlRadiance.getB());
        }
        // Multiply with reflectivity on leaf elements only
        Coefficientsmcrad::stchsRadMltplCoeff(elem->getRd(), elem->getReceivedRadiance(), elem->basis);
    }

    reflectCallback(elem, ((double)(numberOfRaysToShoot)) / sumOfProbabilities);

    const double kFlux = ((double)(M_PI)) * elem->getArea();
    StochasticRelaxation::activeState().unShotFlux = ColorRgb(
        StochasticRelaxation::activeState().unShotFlux.getR() + kFlux * elem->getUnShotRadiance()[0].getR(),
        StochasticRelaxation::activeState().unShotFlux.getG() + kFlux * elem->getUnShotRadiance()[0].getG(),
        StochasticRelaxation::activeState().unShotFlux.getB() + kFlux * elem->getUnShotRadiance()[0].getB());
    StochasticRelaxation::activeState().totalFlux = ColorRgb(
        StochasticRelaxation::activeState().totalFlux.getR() + kFlux * elem->getRadiance()[0].getR(),
        StochasticRelaxation::activeState().totalFlux.getG() + kFlux * elem->getRadiance()[0].getG(),
        StochasticRelaxation::activeState().totalFlux.getB() + kFlux * elem->getRadiance()[0].getB());
    const double kImpFlux = ((double)(M_PI)) * elem->getArea() * (elem->importance - elem->sourceImportance);
    StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux = ColorRgb(
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getR() + kImpFlux * elem->getUnShotRadiance()[0].getR(),
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getG() + kImpFlux * elem->getUnShotRadiance()[0].getG(),
        StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux.getB() + kImpFlux * elem->getUnShotRadiance()[0].getB());
    StochasticRelaxation::activeState().unShotYmp += (elem->getArea() * Math::abs(elem->unShotImportance));
    StochasticRelaxation::activeState().totalYmp += elem->getArea() * elem->importance;
}

void
StochasticJacobi::stochasticJacobiPush(const StochasticRadiosityElement *parent, StochasticRadiosityElement *child) {
    if ( getRadianceCallback ) {
        if ( parent->isCluster() && !child->isCluster() ) {
            // Multiply with reflectance (See PropRadnTClustIstrp() above)
            ColorRgbMutable rad = parent->getReceivedRadiance()[0];
            rad = ColorRgbMutable(
                rad.getR() * child->getRd().getR(),
                rad.getG() * child->getRd().getG(),
                rad.getB() * child->getRd().getB());
            StochasticRadiosityElement::stchsRadElemPushRadn(parent, child, &rad, child->getReceivedRadiance());
        } else
            StochasticRadiosityElement::stchsRadElemPushRadn(parent, child, parent->getReceivedRadiance(), child->getReceivedRadiance());
    }

    if ( getImportanceCallback ) {
        StochasticRadiosityElement::stchsRadElemPushImp(&parent->receivedImportance, &child->receivedImportance);
    }
}

void
StochasticJacobi::stochasticJacobiPull(StochasticRadiosityElement *parent, const StochasticRadiosityElement *child) {
    if ( getRadianceCallback ) {
        StochasticRadiosityElement::stchsRadElemPullRadn(parent, child, parent->getRadiance(), child->getRadiance());
        StochasticRadiosityElement::stchsRadElemPullRadn(parent, child, parent->getUnShotRadiance(), child->getUnShotRadiance());
    }
    if ( getImportanceCallback ) {
        StochasticRadiosityElement::stchsRadElemPullImp(parent, child, &parent->importance, &child->importance);
        StochasticRadiosityElement::stchsRadElemPullImp(parent, child, &parent->unShotImportance, &child->unShotImportance);
    }
}

/**
Clears everything to be pulled from children elements to zero
*/
void
StochasticJacobi::stochasticJacobiClearElement(StochasticRadiosityElement *parent) {
    if ( getRadianceCallback ) {
        Coefficientsmcrad::stchsRadClearCoeff(parent->getRadiance(), parent->basis);
        Coefficientsmcrad::stchsRadClearCoeff(parent->getUnShotRadiance(), parent->basis);
    }
    if ( getImportanceCallback ) {
        parent->importance = parent->unShotImportance = 0.0;
    }
}

void
StochasticJacobi::stchsJacPushUpdPullChld(Element *element) {
    StochasticRadiosityElement *child = ((StochasticRadiosityElement *)(element));
    StochasticRadiosityElement *parent = ((StochasticRadiosityElement *)(child->getParent()));
    stochasticJacobiPush(parent, child);
    stochasticJacobiPushUpdatePull(child);
    stochasticJacobiPull(parent, child);
}

void
StochasticJacobi::stochasticJacobiPushUpdatePull(Element *element) {
    StochasticRadiosityElement *stochasticRadiosityElement = ((StochasticRadiosityElement *)(element));
    if ( stochasticRadiosityElement != NULL && stochasticRadiosityElement->isLeaf() ) {
        stochasticJacobiUpdateElement(stochasticRadiosityElement);
    } else if ( element != NULL ) {
        // Not a leaf element
        stochasticJacobiClearElement(stochasticRadiosityElement);
        element->traverseAllChildren(stchsJacPushUpdPullChld);
    }
}

void
StochasticJacobi::stchsJacPullRdEdFromChld(Element *element) {
    StochasticRadiosityElement *child = ((StochasticRadiosityElement *)(element));
    StochasticRadiosityElement *parent = ((StochasticRadiosityElement *)(child->getParent()));

    stochasticJacobiPullRdEd(child);

    parent->setEd(ColorRgbMutable(
        parent->getEd().getR() + (child->getArea() / parent->getArea()) * child->getEd().getR(),
        parent->getEd().getG() + (child->getArea() / parent->getArea()) * child->getEd().getG(),
        parent->getEd().getB() + (child->getArea() / parent->getArea()) * child->getEd().getB()));
    parent->setRd(ColorRgbMutable(
        parent->getRd().getR() + (child->getArea() / parent->getArea()) * child->getRd().getR(),
        parent->getRd().getG() + (child->getArea() / parent->getArea()) * child->getRd().getG(),
        parent->getRd().getB() + (child->getArea() / parent->getArea()) * child->getRd().getB()));
    if ( parent->isCluster() )
        parent->setRd(ColorRgbMutable(1.0, 1.0, 1.0));
}

void
StochasticJacobi::stochasticJacobiPullRdEd(StochasticRadiosityElement *element) {
    if ( element == NULL || element->isLeaf() || (!element->isCluster() && !StochasticRadiosityElement::stchsRadElemITex(element)) ) {
        return;
    }

    element->setEd(ColorRgbMutable(0.0, 0.0, 0.0));
    element->setRd(ColorRgbMutable(0.0, 0.0, 0.0));
    element->traverseAllChildren(stchsJacPullRdEdFromChld);
}

void
StochasticJacobi::stchsJacPushUpdPullSwp() {
    // Update radiance, compute new total and un-shot flux
    StochasticRelaxation::activeState().unShotFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().unShotYmp = 0.0;
    StochasticRelaxation::activeState().totalFlux = ColorRgb(0.0, 0.0, 0.0);
    StochasticRelaxation::activeState().totalYmp = 0.0;
    StochasticRelaxation::activeState().indrcImpWghtdUnShotFlux = ColorRgb(0.0, 0.0, 0.0);

    // Update reflectances and emittances (refinement yields more accurate estimates
    // on textured surfaces)
    stochasticJacobiPullRdEd(ElementHierarchyState::activeState().topCluster);

    stochasticJacobiPushUpdatePull(ElementHierarchyState::activeState().topCluster);
}

/**
Generic routine for Stochastic Jacobi iterations:
- nr_rays: nr of rays to use
- getRadianceCallBack: routine returning radiance (total or un-shot) to be
propagated for a given element, or NULL if no radiance propagation is
required.
- getImportanceCallBack: same, but for importance.
- updateCallBack: routine updating total, un-shot and source radiance and/or
importance based on result received during the iteration.

The operation of this routine is further controlled by stochastic relaxation
state parameters:
- constantControlVariate: perform constant control variate variance reduction
- bidirectionalTransfers: use lines bidirectionally
- importanceDriven: importance-driven radiance propagation
- radianceDriven: radiance-driven importance propagation
- hierarchy.do_h_meshing, hierarchy.clustering: hierarchical refinement/clustering

This routine updates global ray counts and total/un-shot power/importance statistics.

CAVEAT: propagate either radiance or importance alone. Simultaneous
propagation of importance and radiance does not work yet.
*/
void
StochasticJacobi::doStochasticJacobiIteration(
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
    long numberOfRays,
    GetRadianceCallback getRadianceCallBack,
    GetImportanceCallback getImportanceCallBack,
    UpdateCallback updateCallBack,
    const ArrayList<Patch *> *scenePatches,
    RenderOptions *renderOptions,
    double epsilon)
{
    stochasticJacobiInitGlobals(((int)(numberOfRays)), getRadianceCallBack, getImportanceCallBack, updateCallBack);
    stochasticJacobiPrintMessage(numberOfRays);
    if ( !stochasticJacobiSetup(scenePatches, epsilon) ) {
        return;
    }
    stochasticJacobiShootRays(sceneQuery, sceneWorldSceneQueryWorkspace, scenePatches, renderOptions, epsilon);
    stchsJacPushUpdPullSwp();
}

#endif
