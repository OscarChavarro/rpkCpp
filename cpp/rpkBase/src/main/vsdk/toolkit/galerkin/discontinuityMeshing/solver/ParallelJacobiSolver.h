#ifndef __PARALLEL_JACOBI_SOLVER__
#define __PARALLEL_JACOBI_SOLVER__

#include "java/lang/Runnable.h"
#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/scene/SceneRadiometry.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterLink.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

/**
The global pass of the discontinuity meshing method: Jacobi iterations of
the constant-basis hierarchical radiosity system over the triangle element
trees, in phases in which every value is written by one task in a fixed
order (doc/discontinuityMeshing.md, "Parallel Jacobi, deterministic by
construction"). Before the first iteration: the source levels, the source
polygons and the discontinuity location (each patch by its own task), then
the initial links. Every iteration:

- A. evaluate: the decision of every link (keep, split the receiver, split
  the source); the elements to split are requested per worker;
- B. split: serial, the requested leaves in tree order (patch order,
  pre-order), so the new element ids do not depend on the workers;
- C. relink: every link whose decision is a split is replaced by the links
  of the children, with their form factors;
- A to C repeat until no link asks for a split;
- D. gather: received radiance = sum over the links, in list order;
- E. push-pull, which also gives the radiance of the next iteration.
The local pass (the local mesh of every patch) is built on request, after
an iteration, by buildLocalPass.

Triangle-link phases run over patches, handed out to workers by an atomic
counter. Cluster-link evaluation and relinking use worker-owned requests and
outputs, with an ordered merge. Cluster gathering gives each receiver one
writer and preserves its link order. With one thread the same phases run in
the calling thread.
*/
class ParallelJacobiSolver {
  private:
    static constexpr CubatureDegree RECEIVER_CUBATURE_DEGREE = CubatureDegree::DEGREE_5;
    static constexpr CubatureDegree SOURCE_CUBATURE_DEGREE = CubatureDegree::DEGREE_4;
    // Guard against a refinement that would not end
    static constexpr int MAXIMUM_REFINEMENT_ROUNDS = 64;

    enum class Phase {
        SOURCE_LEVELS,
        LOCATION,
        EVALUATE,
        EVALUATE_CLUSTERS,
        RELINK,
        GATHER,
        PUSH_PULL,
        LOCAL_PASS
    };

    enum class LinkDecision {
        KEEP,
        SPLIT_RECEIVER,
        SPLIT_SOURCE
    };

    /**
    The task of one worker in one phase: takes patches from the counter of
    the phase until there are none left
    */
    class PhaseWorker final : public java::Runnable {
      private:
        ParallelJacobiSolver *solver;
        Phase phase;
        int worker;
      public:
        PhaseWorker(ParallelJacobiSolver *inSolver, Phase inPhase, int inWorker);
        void run() final;
    };

    const DiscontinuityMeshingConfiguration configuration;
    const java::ArrayList<PatchMesh *> *meshes;
    ClusterHierarchy clusters;
    java::ArrayList<ClusterLink> clusterLinks;
    ClusterRelinkResult *clusterRelinkResults;
    int *clusterGatherHeads;
    int *clusterGatherNext;
    int *clusterGatherTasks;
    int clusterGatherTaskCount;
    const SceneQuery *sceneQuery;
    const TriangleCubatureRule receiverRule;
    const TriangleCubatureRule sourceRule;
    const int numberOfThreads;
    const double minimumArea;
    const double powerErrorThresholdNumerator;
    const VisibilityClassifier classifier;
    java::ArrayList<WorkerScratch *> scratch; // One per worker, owned
    java::ArrayList<SourcePolygon *> sources; // Owned
    int currentLevel; // Level whose sources the SOURCE_LEVELS phase looks for
    java::AtomicLong nextMesh;
    java::AtomicLong nextClusterLink;
    int nextElementId;
    int iterationNumber;
    int refinementRounds;
    long long numberOfLinks;
    double epsilon;
    double locationSeconds;
    double globalSeconds;
    double localSeconds; // Of the last local pass
    long long localTriangles;

    // Not copyable: declared, not defined
    ParallelJacobiSolver(const ParallelJacobiSolver &);
    ParallelJacobiSolver &operator=(const ParallelJacobiSolver &);

    void runPhase(Phase phase);
    void prepareDiscontinuities();
    void findDirectLight(PatchMesh *mesh, WorkerScratch *workerScratch) const;
    void workOnPhase(Phase phase, int worker);
    void processMesh(Phase phase, PatchMesh *mesh, WorkerScratch *workerScratch);

    LinkDecision decide(const TriangleLink *link) const;
    void evaluateTree(const TriangleElement *element, WorkerScratch *workerScratch) const;
    void relinkTree(TriangleElement *element, WorkerScratch *workerScratch);
    bool splitRequested();
    void splitTree(TriangleElement *element);
    void addPair(const ClusterPair &pair, java::ArrayList<ClusterLink> *output);
    void initialClusterLinks();
    void evaluateClusterLink(int index, WorkerScratch *work);
    void relinkClusterLinks();
    void relinkClusterLink(int index, WorkerScratch *work);
    void addRelinkedPair(const ClusterPair &pair, ClusterRelinkResult *output, WorkerScratch *work);
    void gatherClusterLinks();
    void gatherClusterReceiver(int index);
    static void clearClusterReceived(ClusterNode *node);

    void gatherTree(TriangleElement *element);
    static ColorRgb pushPullTree(TriangleElement *element, const ColorRgb &receivedAbove, const PatchMesh *mesh);
    static long long countLinks(const TriangleElement *element);
    void buildLocalMesh(PatchMesh *mesh, WorkerScratch *workerScratch) const;

  public:
    /**
    @param firstElementId id of the first element the solver creates
    */
    ParallelJacobiSolver(
        const DiscontinuityMeshingConfiguration &inConfiguration,
        const java::ArrayList<PatchMesh *> *inMeshes,
        const RpkGeometry *clusteredGeometry,
        const java::ArrayList<PatchMesh *> &meshesByFace,
        const SceneQuery *inSceneQuery,
        const SceneRadiometry *radiometry,
        int firstElementId);
    ~ParallelJacobiSolver();

    /** One Jacobi iteration; the first one links the root elements first */
    void iterate(double inEpsilon);

    /** The local mesh of every patch from the current solution, unless the local pass is disabled */
    void buildLocalPass();

    int getIterationNumber() const;
    int getNumberOfElements() const;
    int getNumberOfClusters() const;
    long long getNumberOfLinks() const;
    long long getNumberOfClusterLinks() const;
    int getRefinementRounds() const;
    long long getShadowRays() const;
    const java::ArrayList<SourcePolygon *> &getSources() const;

    /** Wall time of the source levels and the discontinuity location */
    double getLocationSeconds() const;

    /** Wall time of the global pass (links and iterations), all iterations */
    double getGlobalSeconds() const;

    /** Wall time of the last local pass */
    double getLocalSeconds() const;

    /** Triangles of the last local pass */
    long long getLocalTriangles() const;
};

#endif
