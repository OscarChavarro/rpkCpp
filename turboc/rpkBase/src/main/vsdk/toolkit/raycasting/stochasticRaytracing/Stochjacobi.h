#ifndef __STOCHJACOBI__
#define __STOCHJACOBI__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgbMutable.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Link.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"

/**
Generic routine for Stochastic Jacobi iterations:
- nr_rays: nr of rays to use
- getRadianceCallBack: routine returning radiance (total or un-shot) to be
propagated for a given element, or NULL if not radiance propagation is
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
class StochasticJacobi{
  private:
    typedef ColorRgbMutable *(*GetRadianceCallback)(const StochasticRadiosityElement *);
    typedef double (*GetImportanceCallback)(const StochasticRadiosityElement *);
    typedef void (*UpdateCallback)(StochasticRadiosityElement *elem, double w);
    static GetRadianceCallback getRadianceCallback;
    static GetImportanceCallback getImportanceCallback;
    static UpdateCallback reflectCallback;
    static int useControlVariate;
    static int numberOfRaysToShoot;
    static double sumOfProbabilities;

    static void stochasticJacobiInitGlobals( int numberOfRays, GetRadianceCallback getRadianceCallBack, GetImportanceCallback getImportanceCallBack, UpdateCallback updateCallBack);
    static void stochasticJacobiPrintMessage(long numberOfRays);
    static double stochasticJacobiProbability(const StochasticRadiosityElement *elem, double epsilon);
    static void stchsJacElemClearAccums(StochasticRadiosityElement *elem);
    static void stochasticJacobiElementSetup(Element *element);
    static bool stochasticJacobiSetup(const ArrayList<Patch *> *scenePatches, double epsilon);
    static ColorRgbMutable stchsJacGetSrcRadn(const StochasticRadiosityElement *src, double us, double vs);
    static void stchsJacPropRadnTSurf( StochasticRadiosityElement *rcv, double ur, double vr, ColorRgbMutable rayPower, const StochasticRadiosityElement *src, double fraction, double weight);
    static void stchsJacPropRadnTClustIstrp( StochasticRadiosityElement *cluster, ColorRgbMutable rayPower, const StochasticRadiosityElement *src, double fraction, double weight);
    static void stchsJacPropRadnClustRec( StochasticRadiosityElement *currentElement, ColorRgbMutable rayPower, Ray *ray, double dir, double projectedArea, double fraction);
    static void stchsJacPropRadnTClustOrntd( StochasticRadiosityElement *cluster, ColorRgbMutable rayPower, Ray *ray, double dir, const StochasticRadiosityElement *src, double projectedArea, double fraction, double weight);
    static void stchsJacPropRadn( const StochasticRadiosityElement *src, double us, double vs, StochasticRadiosityElement *rcv, double ur, double vr, double src_prob, double rcv_prob, Ray *ray, double dir, double epsilon);
    static void stchsJacPropImp( const StochasticRadiosityElement *src, double us, double vs, StochasticRadiosityElement *rcv, double ur, double vr, double src_prob, double rcv_prob, const Ray *ray, double dir, double epsilon);
    static double stchsJacRecvPrjctArea( const StochasticRadiosityElement *cluster, Ray *ray, double dir);
    static void stchsJacRecvPrjctAreaRec( const StochasticRadiosityElement *currentElement, Ray *ray, double dir, double *area);
    static void stchsJacRfnAPropRadn( const StochasticRadiosityElement *src, double us, double vs, StochasticRadiosityElement *P, double up, double vp, StochasticRadiosityElement *Q, double uq, double vq, double src_prob, double rcv_prob, Ray *ray, double dir, const RenderOptions *renderOptions, double epsilon);
    static void stchsJacRfnAPropImp( const StochasticRadiosityElement *P, double up, double vp, StochasticRadiosityElement *Q, double uq, double vq, double src_prob, double rcv_prob, const Ray *ray, double dir, double epsilon);
    static void stchsJacRfnAProp( StochasticRadiosityElement *P, double up, double vp, StochasticRadiosityElement *Q, double uq, double vq, Ray *ray, const RenderOptions *renderOptions, double epsilon);
    static double *stochasticJacobiNextSample( StochasticRadiosityElement *elem, int nMostSignificantBit, NiederreiterIndex mostSignificantBit1, NiederreiterIndex rMostSignificantBit2, double *zeta);
    static void stchsJacUnfrmHitCrdnt(const RpkRayHit *hit, double *uHit, double *vHit, double epsilon);
    static void stochasticJacobiElementShootRay( const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, StochasticRadiosityElement *src, int nMostSignificantBit, NiederreiterIndex mostSignificantBit1, NiederreiterIndex rMostSignificantBit2, const RenderOptions *renderOptions, double epsilon);
    static void stchsJacElemShtRays( const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, StochasticRadiosityElement *element, int raysThisElem, const RenderOptions *renderOptions, double epsilon);
    static void stchsJacShtRaysRec( const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, StochasticRadiosityElement *element, double rnd, long *rayCount, double *cumulative, RenderOptions *renderOptions, double epsilon);
    static void stochasticJacobiShootRays( const SceneQuery *sceneQuery, SceneQueryWorkspace *sceneWorldSceneQueryWorkspace, const ArrayList<Patch *> *scenePatches, RenderOptions *renderOptions, double epsilon);
    static void stochasticJacobiUpdateElement(StochasticRadiosityElement *elem);
    static void stochasticJacobiPush(const StochasticRadiosityElement *parent, StochasticRadiosityElement *child);
    static void stochasticJacobiPull(StochasticRadiosityElement *parent, const StochasticRadiosityElement *child);
    static void stchsJacPushUpdPullChld(Element *element);
    static void stochasticJacobiPushUpdatePull(Element *element);
    static void stochasticJacobiClearElement(StochasticRadiosityElement *parent);
    static void stchsJacPullRdEdFromChld(Element *element);
    static void stochasticJacobiPullRdEd(StochasticRadiosityElement *element);
    static void stchsJacPushUpdPullSwp();
    static void stchsJacInitPushRayIndx(Element *element);

  public:

    static void doStochasticJacobiIteration(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneWorldSceneQueryWorkspace,
        long numberOfRays,
        GetRadianceCallback getRadianceCallBack,
        GetImportanceCallback getImportanceCallBack,
        UpdateCallback updateCallBack,
        const ArrayList<Patch *> *scenePatches,
        RenderOptions *renderOptions,
        double epsilon);
};

#endif
