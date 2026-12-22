#ifndef __DISCONTINUITY_MESHING_RADIANCE_METHOD__
#define __DISCONTINUITY_MESHING_RADIANCE_METHOD__

#include <cstdio>

#include "java/util/ArrayList.h"
#include "java/util/concurrent/atomic/AtomicLong.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver.h"

/**
Hierarchical radiosity with discontinuity meshing over triangle elements
[LISC1993], solved with parallel Jacobi iterations
(doc/discontinuityMeshing.md). Independent of the Galerkin engine next to
it: it keeps its own element trees (PatchMesh, one per patch) and gives no
element to the scene's RadianceElementTable.
*/
class DiscontinuityMeshingRadianceMethod final : public RadianceMethod {
  private:
    static constexpr int STATS_LENGTH = 2000;

    DiscontinuityMeshingConfiguration configuration;
    java::ArrayList<PatchMesh *> meshes; // Owned, in patch order
    java::ArrayList<PatchMesh *> meshByFaceIndex; // Not owned; null where no patch has the face index
    ParallelJacobiSolver *solver;
    int numberOfElements;
    double seconds;
    bool segmentsWritten;
    // The local pass is built on the first smooth radiance query after an iteration
    mutable java::ReentrantLock localPassLock;
    mutable java::AtomicLong localPassIteration; // Iteration of the local meshes; -1 for none
    mutable char stats[STATS_LENGTH];

    // Not copyable: declared, not defined
    DiscontinuityMeshingRadianceMethod(const DiscontinuityMeshingRadianceMethod &);
    DiscontinuityMeshingRadianceMethod &operator=(const DiscontinuityMeshingRadianceMethod &);

    void freeMeshes();
    void updateStats() const;
    void ensureLocalPass() const;
    void writeSegments() const;
    void writeElements() const;
    static void writeLeaves(FILE *file, const PatchMesh *mesh, const TriangleElement *element);
    long countSegments() const;
    long countUnclassifiedPairs() const;
    long countUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause cause) const;

  public:
    DiscontinuityMeshingRadianceMethod();
    ~DiscontinuityMeshingRadianceMethod() final;

    /** The option values of the next solve; to be called before initialize */
    void setConfiguration(const DiscontinuityMeshingConfiguration &newConfiguration);
    const DiscontinuityMeshingConfiguration &getConfiguration() const;

    const char *getRadianceMethodName() const final;
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions) final;
    bool doStep(Scene *scene, bool backfaceCulling, double epsilon) final;
    void terminate(java::ArrayList<Patch *> *scenePatches) final;
    ColorRgb getRadiance(
        const CameraRaySampler *camera,
        const Patch *patch,
        double u,
        double v,
        Vector3Dd dir,
        bool smoothShading,
        double epsilon) const final;
    RpkElement *createPatchData(Patch *patch) final;
    void destroyPatchData(Patch *patch) final;
    char *getStats() const final;
};

#endif
