#ifndef __WORKER_SCRATCH__
#define __WORKER_SCRATCH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"

class TriangleElement;

/**
The mutable buffers of one worker of the discontinuity meshing solver: its
workspace for the visibility queries of the solve, a
Weiler-Atherton clipper (it has mutable state), the elements
whose split it requests during a refinement round, and its counters.
Owned and used by one thread at a time.
*/
class WorkerScratch {
  private:
    GalerkinVisibilityWorkspace *visibilityWorkspace; // Owned
    WeilerAthertonPolygonClipper clipper;
    ArrayList<TriangleElement *> splitRequests;
    long long shadowRays;
    long long linksToRefine;

    // Not copyable: declared, not defined
    WorkerScratch(const WorkerScratch &);
    WorkerScratch &operator=(const WorkerScratch &);

  public:
    explicit WorkerScratch(const GalerkinVisibilityQuery *visibilityQuery);
    ~WorkerScratch();

    GalerkinVisibilityWorkspace *getVisibilityWorkspace();
    WeilerAthertonPolygonClipper *getClipper();
    ArrayList<TriangleElement *> *getSplitRequests();
    long long getShadowRays() const;
    void countShadowRay();

    /** Links of the current refinement round whose decision is a split */
    long long getLinksToRefine() const;
    void countLinkToRefine();
    void clearLinksToRefine();
};

#endif
