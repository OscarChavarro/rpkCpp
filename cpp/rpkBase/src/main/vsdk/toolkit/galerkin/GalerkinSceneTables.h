#ifndef __GALERKIN_SCENE_TABLES__
#define __GALERKIN_SCENE_TABLES__

#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/RpkGeometry.h"

/**
Turns the RenderPark scene into the inputs of the Galerkin solvers of Vitral
(the hierarchical one and the discontinuity meshing one): the rows of the
face table, the nodes of the geometry table and the radiometry. The face
index of a patch is its row in the face table.
*/
class GalerkinSceneTables final {
  private:
    // Not instantiable: declared, not defined
    GalerkinSceneTables();

  public:
    /**
    Adds the face of the patch to the table: its geometry, its diffuse
    reflectance and emittance, whether it is a light source and its twin
    */
    static void addFace(GalerkinFaceTable *faces, const Patch *patch);

    /**
    Adds the node of the geometry and, below it, the nodes of its children (an
    aggregate) or the faces it lists; returns the node
    */
    static int addGeometryNode(GalerkinGeometryTable *table, const RpkGeometry *geometry);

    static GalerkinRadiometry radiometry(const Scene *scene);
};

#endif
