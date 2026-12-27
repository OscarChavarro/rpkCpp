#ifndef __GALERKIN_RADIANCE_METHOD__
#define __GALERKIN_RADIANCE_METHOD__

#include <cstdarg>

#include "java/lang/String.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinDirectPotentials.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/galerkin/GalerkinHierarchyView.h"
#include "vsdk/toolkit/galerkin/GalerkinSceneVisibility.h"

/**
Galerkin radiosity in RenderPark: the adapter between the RenderPark scene and
the GalerkinSolver of Vitral, with the following variants:
- With or without hierarchical refinement
- With or without clusters
- With Jacobi, Gauss-Seidel or South well iterations
- With potential-driven or not
It gives the solver the face table, the geometry table, the radiometry, the
direct potentials and the visibility query of the scene, and turns its
radiance into the colors of the faces and the radiance of the image.
*/
class GalerkinRadianceMethod final : public RadianceMethod {
  private:
    static constexpr int STRING_LENGTH = 2000;

    // The inputs of the solve: declared before the solver, which uses them
    // until it is destroyed
    // The faces of the scene as the solver sees them, filled by createPatchData
    GalerkinFaceTable faces;
    // The cluster hierarchy and the scene hierarchy as the solver sees them, filled by initialize
    GalerkinGeometryTable geometries;
    // The direct potentials of the faces, copied from the scene before each iteration
    GalerkinDirectPotentials directPotentials;
    // The solver's visibility query over the scene (owned, created by initialize)
    GalerkinSceneVisibility *visibility;
    const ToneMappingContext *toneMapOptions; // Not owned; set by initialize

    GalerkinSolver solver;
    GalerkinHierarchyView hierarchyView;

    // Not copyable: declared, not defined
    GalerkinRadianceMethod(const GalerkinRadianceMethod &);
    GalerkinRadianceMethod &operator=(const GalerkinRadianceMethod &);

    void buildGeometryTable(const Scene *scene);
    void deleteVisibility();
    void copyInputs(const Scene *scene);

    // The color of a face (and of its vertices) for the viewer, from the
    // radiance of the solution
    void recomputePatchColor(const Scene *scene, int patch) const;
    void updateColors(const Scene *scene);

    static java::String formatToString(const char *format, va_list arguments);
    static void appendStatsText(char *buffer, int *offset, const char *format, ...);

  public:
    GalerkinRadianceMethod();
    ~GalerkinRadianceMethod() final;

    /** The solver: its state takes the options of the solve before initialize */
    GalerkinSolver &getSolver();
    const GalerkinSolver &getSolver() const;

    const char *getRadianceMethodName() const final;
    void initialize(Scene *scene, ToneMappingContext *toneMapOptions) final;
    bool doStep(Scene *scene, bool backfaceCulling, double epsilon) final;
    void terminate(java::ArrayList<Patch *> *scenePatches) final;
    ColorRgb getRadiance(const CameraRaySampler *camera, const Patch *patch, double u, double v, Vector3Dd dir, bool smoothShading, double epsilon) const final;
    RpkElement *createPatchData(Patch *patch) final;
    void destroyPatchData(Patch *patch) final;
    char *getStats() const final;
    void readSolution(const Scene *scene, const char *consumer) final;
    const RadianceHierarchyView *getHierarchyView() const final;
};

#endif
