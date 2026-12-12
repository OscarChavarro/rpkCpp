#ifndef __WORKER_SCRATCH__
#define __WORKER_SCRATCH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/scene/SceneQuery.h"

class TriangleElement;

/**
The mutable buffers of one worker of the discontinuity meshing solver: its
workspace for the scene's visibility queries, a hit record, a
Weiler-Atherton clipper (it has mutable state), the elements
whose split it requests during a refinement round, and its counters.
Owned and used by one thread at a time.
*/
class WorkerScratch {
  private:
    SceneQueryWorkspace *sceneQueryWorkspace; // Owned
    RpkRayHit hitStore;
    WeilerAthertonPolygonClipper clipper;
    java::ArrayList<TriangleElement *> splitRequests;
    long long shadowRays;
    long long linksToRefine;

    // Not copyable: declared, not defined
    WorkerScratch(const WorkerScratch &);
    WorkerScratch &operator=(const WorkerScratch &);

  public:
    explicit WorkerScratch(const SceneQuery *sceneQuery);
    ~WorkerScratch();

    SceneQueryWorkspace *getSceneQueryWorkspace();
    RpkRayHit *getHitStore();
    WeilerAthertonPolygonClipper *getClipper();
    java::ArrayList<TriangleElement *> *getSplitRequests();
    long long getShadowRays() const;
    void countShadowRay();

    /** Links of the current refinement round whose decision is a split */
    long long getLinksToRefine() const;
    void countLinkToRefine();
    void clearLinksToRefine();
};

#endif
