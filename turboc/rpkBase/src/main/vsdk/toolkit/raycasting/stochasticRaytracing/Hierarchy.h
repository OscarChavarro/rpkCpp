#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

/**
Hierarchical refinement stuff (includes Jan's elementP.h)
*/

#ifndef __HIERARCHY__
#define __HIERARCHY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Link.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/HierarchyClusteringMode.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"

class Hierarchy{
    #define DEFAULT_EH_EPSILON ((double)5e-4)
    #define DEFAULT_EH_MINIMUM_AREA ((double)1e-6)
    #define DEFAULT_EH_HIERARCHICAL_MESHING true
    #define DEFAULT_EH_T_VERTEX_ELIMINATION true
    #define DEFAULT_EH_CLUSTERING ORIENTED_CLUSTERING

  private:

    static Link *dontRefineCallBack( Link *link, StochasticRadiosityElement *rcvtop, double *ur, double *vr, StochasticRadiosityElement *srctop, double *us, double *vs, const RenderOptions *renderOptions);
    static Link *subdivideReceiverCallBack( Link *link, StochasticRadiosityElement *rcvtop, double *ur, double *vr, StochasticRadiosityElement *srctop, double *us, double *vs, const RenderOptions *renderOptions);
    static Link *subdivideSourceCallBack( Link *link, StochasticRadiosityElement *rcvtop, double *ur, double *vr, StochasticRadiosityElement *srctop, double *us, double *vs, const RenderOptions *renderOptions);
    static bool selfLink(const Link *link);
    static double formFactorEstimate(const StochasticRadiosityElement *rcv, const StochasticRadiosityElement *src);
    static bool lowPowerLink(const Link *link, const Statistics *statistics, double epsilon);
    static REFINE_ACTION subDivideLargest(const Link *link);

  public:
    static REFINE_ACTION powerOracle(const Link *link);
    static Link topLink(StochasticRadiosityElement *rcvTop, StochasticRadiosityElement *srcTop);
    static Link *hierarchyRefine( Link *link, StochasticRadiosityElement *rcvTop, double *ur, double *vr, StochasticRadiosityElement *srcTop, double *us, double *vs, ORACLE evaluateLink, const RenderOptions *renderOptions);

    static void elementHierarchyDefaults();
    static void elementHierarchyInit(RpkGeometry *clusteredWorldGeometry);
    static void elementHierarchyTerminate(const ArrayList<Patch *> *scenePatches);
};

#endif
