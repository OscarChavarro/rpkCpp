#ifndef __PARALLEL_JACOBI_SOLVER__
#define __PARALLEL_JACOBI_SOLVER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterHierarchy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterRelinkResult.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/MemoryGuard.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerPool.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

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

The phases run on a WorkerPool created with the solver, whose threads live
as long as it. Triangle-link phases run over patches, handed out to workers
by an atomic counter. A MemoryGuard stops the solve when the resident
memory goes over the limit of the configuration. Cluster-link evaluation and relinking use worker-owned requests and
outputs, with an ordered merge. Cluster gathering gives each receiver one
writer and preserves its link order. With one thread the same phases run in
the calling thread.

Turbo C++ port: there are no threads (none under DOS). The pool runs its
single worker in the calling thread and the counters of the phases are plain
fields (takeBlock stands for the getAndAdd of the cpp port's atomic
counters); the phases, blocks and orders are the cpp port's, so is the
solution.
*/
class ParallelJacobiSolver {
  private:
    static const CubatureDegree::Value RECEIVER_CUBATURE_DEGREE = CubatureDegree::DEGREE_5;
    static const CubatureDegree::Value SOURCE_CUBATURE_DEGREE = CubatureDegree::DEGREE_4;
    // Guard against a refinement that would not end
    static const int MAXIMUM_REFINEMENT_ROUNDS = 64;
    // Items a worker takes at once from the shared counters of the cluster phases
    static const long long CLUSTER_LINK_BLOCK = 1024;
    static const long long CLUSTER_GATHER_BLOCK = 16;
    static const long long LOCAL_NODE_BLOCK = 64;
    // Exit status of a solve stopped by the memory guard
    static const int OUT_OF_MEMORY_EXIT_STATUS = 3;
    static const double BYTES_PER_GIB;

    // Scoped enumerations of the cpp port: classes wrapping a plain enum
    class Phase {
      public:
        enum Value {
        SOURCE_LEVELS,
        LOCATION,
        EVALUATE,
        EVALUATE_CLUSTERS,
        RELINK,
        GATHER,
        PUSH_PULL,
        LOCAL_PASS, // Triangulation and nodes of each patch
        LOCAL_SHADE, // Node values, in blocks over the nodes of all the patches
        LOCAL_FINISH // Quadratic triangles and grid of each patch
        };
    };

    class LinkDecision {
      public:
        enum Value {
            KEEP,
            SPLIT_RECEIVER,
            SPLIT_SOURCE
        };
    };

    /**
    The task of one phase on the pool: every worker takes patches (or blocks)
    from the counters of the phase until there are none left
    */
    class PhaseTask : public WorkerPool::Task {
      private:
        /// BORROW: solver that runs the phase; outlives this task.
        ParallelJacobiSolver *solverRef;
        Phase::Value phase;
      public:
        /// BORROW: `inSolverRef`: kept in attribute `solverRef` (see its owner); never deleted
        /// here.
        PhaseTask(ParallelJacobiSolver *inSolverRef, Phase::Value inPhase);
        void work(int worker);
    };

    const DiscontinuityMeshingConfiguration configuration;
    /// BORROW: list of the caller; it and its patch meshes must outlive this solver; never deleted
    /// here.
    const ArrayList<PatchMesh *> *meshesRef;
    ClusterHierarchy clusters;
    ArrayList<ClusterLink> clusterLinks;
    /// OWN: deleted in `ParallelJacobiSolver::relinkClusterLinks`.
    ClusterRelinkResult *clusterRelinkResults;
    /// OWN: deleted in `ParallelJacobiSolver::gatherClusterLinks`.
    int *clusterGatherHeads;
    /// OWN: deleted in `ParallelJacobiSolver::gatherClusterLinks`.
    int *clusterGatherNext;
    /// OWN: deleted in `ParallelJacobiSolver::gatherClusterLinks`.
    int *clusterGatherTasks;
    int clusterGatherTaskCount;
    /// BORROW: visibility query of the caller; must outlive this solver; never deleted here.
    const GalerkinVisibilityQuery *visibilityQueryRef;
    const TriangleCubatureRule receiverRule;
    const TriangleCubatureRule sourceRule;
    const int numberOfThreads;
    const double minimumArea;
    const double powerErrorThresholdNumerator;
    const VisibilityClassifier classifier;
    /// OWN: elements deleted in `ParallelJacobiSolver::~ParallelJacobiSolver`.
    ArrayList<WorkerScratch *> scratch; // One per worker, owned
    /// OWN: deleted in `ParallelJacobiSolver::~ParallelJacobiSolver`.
    WorkerPool *pool; // Owned
    MemoryGuard memoryGuard;
    /// OWN: elements deleted in `ParallelJacobiSolver::~ParallelJacobiSolver`.
    ArrayList<SourcePolygon *> sources; // Owned
    /// OWN: deleted in `ParallelJacobiSolver::prepareDiscontinuities`,
    /// `ParallelJacobiSolver::~ParallelJacobiSolver`.
    OccluderIndex *occluderIndex; // Owned, during the location only
    int currentLevel; // Level whose sources the SOURCE_LEVELS phase looks for
    // The shared counters of the phases (atomic in the cpp port; this port is serial)
    long long nextMesh;
    long long nextClusterLink;
    long long nextLocalNode;
    /// OWN: deleted in `ParallelJacobiSolver::buildLocalPass`.
    long long *localNodeStart; // Of the LOCAL_SHADE phase: first global node index of each patch, and the total
    int numberOfElements;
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

    void runPhase(Phase::Value phase);
    /// BORROW: `counterRef`: valid during the call; never deleted here.
    static long long takeBlock(long long *counterRef, long long block);
    void stopIfOutOfMemory() const;
    void prepareDiscontinuities();
    /// BORROW: `meshRef`, `workerScratchRef`: valid during the call; never deleted here.
    void findDirectLight(PatchMesh *meshRef, WorkerScratch *workerScratchRef) const;
    void workOnPhase(Phase::Value phase, int worker);
    /// BORROW: `meshRef`: kept in attribute `meshRef` (see its owner); never deleted here.
    /// BORROW: `workerScratchRef`: valid during the call; never deleted here.
    void processMesh(Phase::Value phase, PatchMesh *meshRef, WorkerScratch *workerScratchRef);

    /// BORROW: `linkRef`: valid during the call; never deleted here.
    LinkDecision::Value decide(const TriangleLink *linkRef) const;
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call; never deleted here.
    void evaluateTree(const TriangleElement *elementRef, WorkerScratch *workerScratchRef) const;
    /// BORROW: `elementRef`, `workerScratchRef`: valid during the call; never deleted here.
    void relinkTree(TriangleElement *elementRef, WorkerScratch *workerScratchRef);
    BOOLEAN splitRequested();
    /// ARENA: `elementRef`: element of the tree of its `PatchMesh`; deleted with the patch mesh.
    void splitTree(TriangleElement *elementRef);
    /// BORROW: `outputRef`: valid during the call; never deleted here.
    void addPair(const ClusterPair &pair, ArrayList<ClusterLink> *outputRef);
    void initialClusterLinks();
    /// BORROW: `workRef`: valid during the call; never deleted here.
    void evaluateClusterLink(int index, WorkerScratch *workRef);
    void relinkClusterLinks();
    /// BORROW: `workRef`: valid during the call; never deleted here.
    void relinkClusterLink(int index, WorkerScratch *workRef);
    /// BORROW: `outputRef`, `workRef`: valid during the call; never deleted here.
    void addRelinkedPair(const ClusterPair &pair, ClusterRelinkResult *outputRef, WorkerScratch *workRef);
    void gatherClusterLinks();
    void gatherClusterReceiver(int index);
    /// BORROW: `nodeRef`: valid during the call; never deleted here.
    static void clearClusterReceived(ClusterNode *nodeRef);

    /// BORROW: `elementRef`: valid during the call; never deleted here.
    void gatherTree(TriangleElement *elementRef);
    /// BORROW: `elementRef`, `meshRef`: valid during the call; never deleted here.
    static ColorRgb pushPullTree(TriangleElement *elementRef, const ColorRgb &receivedAbove, const PatchMesh *meshRef);
    /// BORROW: `elementRef`: valid during the call; never deleted here.
    static long long countLinks(const TriangleElement *elementRef);
    /// BORROW: `meshRef`: kept in attribute `meshRef` (see its owner); never deleted here.
    void buildLocalMesh(PatchMesh *meshRef) const;
    /// BORROW: `workerScratchRef`: valid during the call; never deleted here.
    void shadeLocalNodes(long long first, long long last, WorkerScratch *workerScratchRef) const;

  public:
    /**
    @param firstElementId id of the first element the solver creates
    */
    /// BORROW: `inMeshesRef`: kept in attribute `meshesRef` (see its owner); never deleted here.
    /// BORROW: `geometriesRef`: valid during the call; never deleted here.
    /// BORROW: `inVisibilityQueryRef`: kept in attribute `visibilityQueryRef` (see its owner);
    /// never deleted here.
    ParallelJacobiSolver(
        const DiscontinuityMeshingConfiguration &inConfiguration,
        const ArrayList<PatchMesh *> *inMeshesRef,
        const GalerkinGeometryTable *geometriesRef,
        int clusterRoot,
        const ArrayList<PatchMesh *> &meshesByFace,
        const GalerkinVisibilityQuery *inVisibilityQueryRef,
        const GalerkinRadiometry &radiometry,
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
    const ArrayList<SourcePolygon *> &getSources() const;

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
