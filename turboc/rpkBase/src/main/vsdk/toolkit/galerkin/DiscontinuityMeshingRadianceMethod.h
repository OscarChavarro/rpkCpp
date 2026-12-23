#ifndef __DM_RADIANCE_METHOD__
#define __DM_RADIANCE_METHOD__

#include <stdio.h>

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneVisibility.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/DiscontinuityMeshingConfiguration.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/ParallelJacobiSolver.h"

/**
Hierarchical radiosity with discontinuity meshing over triangle elements
[LISC1993], solved with parallel Jacobi iterations
(doc/discontinuityMeshing.md). Independent of the Galerkin engine next to
it: it keeps its own element trees (PatchMesh, one per patch) and gives no
element to the scene's RadianceElementTable. The adapter between the
RenderPark scene and the solver of Vitral: it gives the solver the face
table, the geometry table, the radiometry and the visibility query of the
scene (GalerkinSceneTables, GalerkinSceneVisibility), and a material
identifier per face.

Turbo C++ port: the solver is serial (its workers run in the calling
thread), so the local pass needs no lock, and the iteration of the local
meshes is a plain field; Turbo C++ 3.0 has no `mutable`, so the const
queries that build the local pass and the statistics cast `this`.
*/
class DiscontinuityMeshingRadianceMethod : public RadianceMethod {
  private:
    static const int STATS_LENGTH = 2000;

    DiscontinuityMeshingConfiguration configuration;
    ArrayList<PatchMesh *> meshes; // Owned, in patch order
    ArrayList<PatchMesh *> meshByFaceIndex; // Not owned; null where no patch has the face index
    GalerkinFaceTable faces; // The faces of the scene as the solver sees them
    GalerkinGeometryTable geometries; // The cluster hierarchy of the scene
    GalerkinSceneVisibility *visibility; // Owned; the solver's visibility query over the scene
    ParallelJacobiSolver *solver;
    int numberOfElements;
    double seconds;
    bool segmentsWritten;
    // The local pass is built on the first smooth radiance query after an iteration
    long localPassIteration; // Iteration of the local meshes; -1 for none
    char stats[STATS_LENGTH];

    // Not copyable: declared, not defined
    DiscontinuityMeshingRadianceMethod(const DiscontinuityMeshingRadianceMethod &);
    DiscontinuityMeshingRadianceMethod &operator=(const DiscontinuityMeshingRadianceMethod &);

    void freeMeshes();
    static int materialIdOf(ArrayList<const PhongMaterial *> *materials, const PhongMaterial *material);
    void updateStats();
    void ensureLocalPass();
    void writeSegments() const;
    void writeElements() const;
    static void writeLeaves(FILE *file, const PatchMesh *mesh, const TriangleElement *element);
    long countSegments() const;
    long countUnclassifiedPairs() const;
    long countUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause cause) const;

  public:
    DiscontinuityMeshingRadianceMethod();
    ~DiscontinuityMeshingRadianceMethod();

    /** The option values of the next solve; to be called before initialize */
    void setConfiguration(const DiscontinuityMeshingConfiguration &newConfiguration);
    const DiscontinuityMeshingConfiguration &getConfiguration() const;

    const char *getRadianceMethodName() const;
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions);
    bool doStep(Scene *scene, bool backfaceCulling, double epsilon);
    void terminate(ArrayList<Patch *> *scenePatches);
    ColorRgb getRadiance(
        const CameraRaySampler *camera,
        const Patch *patch,
        double u,
        double v,
        Vector3Dd dir,
        bool smoothShading,
        double epsilon) const;
    RpkElement *createPatchData(Patch *patch);
    void destroyPatchData(Patch *patch);
    char *getStats() const;
};

#endif
