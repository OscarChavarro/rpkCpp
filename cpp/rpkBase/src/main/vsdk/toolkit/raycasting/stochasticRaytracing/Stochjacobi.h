#ifndef __STOCHJACOBI__
#define __STOCHJACOBI__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Link.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"

/**
Generic routine for Stochastic Jacobi iterations:
- nr_rays: nr of rays to use
- getRadianceCallBack: routine returning radiance (total or un-shot) to be
propagated for a given element, or nullptr if not radiance propagation is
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
class StochasticJacobi final {
  public:
    using GetRadianceCallback = ColorRgb *(*)(const StochasticRadiosityElement *);
    using GetImportanceCallback = double (*)(const StochasticRadiosityElement *);
    using UpdateCallback = void (*)(StochasticRadiosityElement *elem, double w);

    static void doStochasticJacobiIteration(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        long numberOfRays,
        GetRadianceCallback getRadianceCallBack,
        GetImportanceCallback getImportanceCallBack,
        UpdateCallback updateCallBack,
        const java::ArrayList<Patch *> *scenePatches,
        RendererConfiguration *renderOptions,
        double epsilon);

  private:
    static GetRadianceCallback getRadianceCallback;
    static GetImportanceCallback getImportanceCallback;
    static UpdateCallback reflectCallback;
    static int useControlVariate;
    static int numberOfRaysToShoot;
    static double sumOfProbabilities;

    static void stochasticJacobiInitGlobals(
        int numberOfRays,
        GetRadianceCallback getRadianceCallBack,
        GetImportanceCallback getImportanceCallBack,
        UpdateCallback updateCallBack);
    static void stochasticJacobiPrintMessage(long numberOfRays);
    static double stochasticJacobiProbability(const StochasticRadiosityElement *elem, double epsilon);
    static void stochasticJacobiElementClearAccumulators(StochasticRadiosityElement *elem);
    static void stochasticJacobiElementSetup(Element *element);
    static bool stochasticJacobiSetup(const java::ArrayList<Patch *> *scenePatches, double epsilon);
    static ColorRgb stochasticJacobiGetSourceRadiance(const StochasticRadiosityElement *src, double us, double vs);
    static void stochasticJacobiPropagateRadianceToSurface(
        StochasticRadiosityElement *rcv,
        double ur,
        double vr,
        ColorRgb rayPower,
        const StochasticRadiosityElement *src,
        double fraction,
        double weight);
    static void stochasticJacobiPropagateRadianceToClusterIsotropic(
        StochasticRadiosityElement *cluster,
        ColorRgb rayPower,
        const StochasticRadiosityElement *src,
        double fraction,
        double weight);
    static void stochasticJacobiPropagateRadianceClusterRecursive(
        StochasticRadiosityElement *currentElement,
        ColorRgb rayPower,
        Ray *ray,
        double dir,
        double projectedArea,
        double fraction);
    static void stochasticJacobiPropagateRadianceToClusterOriented(
        StochasticRadiosityElement *cluster,
        ColorRgb rayPower,
        Ray *ray,
        double dir,
        const StochasticRadiosityElement *src,
        double projectedArea,
        double fraction,
        double weight);
    static void stochasticJacobiPropagateRadiance(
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
        double epsilon);
    static void stochasticJacobiPropagateImportance(
        const StochasticRadiosityElement *src,
        double us,
        double vs,
        StochasticRadiosityElement *rcv,
        double ur,
        double vr,
        double src_prob,
        double rcv_prob,
        const Ray *ray,
        double dir,
        double epsilon);
    static double stochasticJacobiReceiverProjectedArea(
        const StochasticRadiosityElement *cluster,
        Ray *ray,
        double dir);
    static void stochasticJacobiReceiverProjectedAreaRecursive(
        const StochasticRadiosityElement *currentElement,
        Ray *ray,
        double dir,
        double *area);
    static void stochasticJacobiRefineAndPropagateRadiance(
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
        const RendererConfiguration *renderOptions,
        double epsilon);
    static void stochasticJacobiRefineAndPropagateImportance(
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
        double epsilon);
    static void stochasticJacobiRefineAndPropagate(
        StochasticRadiosityElement *P,
        double up,
        double vp,
        StochasticRadiosityElement *Q,
        double uq,
        double vq,
        Ray *ray,
        const RendererConfiguration *renderOptions,
        double epsilon);
    static double *stochasticJacobiNextSample(
        StochasticRadiosityElement *elem,
        int nMostSignificantBit,
        NiederreiterIndex mostSignificantBit1,
        NiederreiterIndex rMostSignificantBit2,
        double *zeta);
    static void stochasticJacobiUniformHitCoordinates(const RpkRayHit *hit, double *uHit, double *vHit, double epsilon);
    static void stochasticJacobiElementShootRay(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        StochasticRadiosityElement *src,
        int nMostSignificantBit,
        NiederreiterIndex mostSignificantBit1,
        NiederreiterIndex rMostSignificantBit2,
        const RendererConfiguration *renderOptions,
        double epsilon);
    static void stochasticJacobiElementShootRays(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        StochasticRadiosityElement *element,
        int raysThisElem,
        const RendererConfiguration *renderOptions,
        double epsilon);
    static void stochasticJacobiShootRaysRecursive(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        StochasticRadiosityElement *element,
        double rnd,
        long *rayCount,
        double *cumulative,
        RendererConfiguration *renderOptions,
        double epsilon);
    static void stochasticJacobiShootRays(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        const java::ArrayList<Patch *> *scenePatches,
        RendererConfiguration *renderOptions,
        double epsilon);
    static void stochasticJacobiUpdateElement(StochasticRadiosityElement *elem);
    static void stochasticJacobiPush(const StochasticRadiosityElement *parent, StochasticRadiosityElement *child);
    static void stochasticJacobiPull(StochasticRadiosityElement *parent, const StochasticRadiosityElement *child);
    static void stochasticJacobiPushUpdatePullChild(Element *element);
    static void stochasticJacobiPushUpdatePull(Element *element);
    static void stochasticJacobiClearElement(StochasticRadiosityElement *parent);
    static void stochasticJacobiPullRdEdFromChild(Element *element);
    static void stochasticJacobiPullRdEd(StochasticRadiosityElement *element);
    static void stochasticJacobiPushUpdatePullSweep();
    static void stochasticJacobiInitPushRayIndex(Element *element);
};

#endif
