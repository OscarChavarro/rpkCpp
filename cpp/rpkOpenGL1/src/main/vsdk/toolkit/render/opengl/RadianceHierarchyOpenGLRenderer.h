#ifndef __RADIANCE_HIERARCHY_OPEN_GL_RENDERER__
#define __RADIANCE_HIERARCHY_OPEN_GL_RENDERER__

#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#include "vsdk/toolkit/scene/RadianceElementTable.h"
#include "vsdk/toolkit/scene/RadianceHierarchyView.h"
#include "vsdk/toolkit/scene/Scene.h"

/**
Renders the element hierarchies of the radiance method bound to a scene,
through the RadianceHierarchyView the method publishes in the scene's
RadianceElementTable: the leaf elements of every face, flat or Gouraud
shaded with the radiance the method displays, and their outlines
*/
class RadianceHierarchyOpenGLRenderer {
  private:
    // Element render modes, additive
    static constexpr int OUTLINE_MODE = 0x01;
    static constexpr int FLAT_MODE = 0x02;
    static constexpr int GOURAUD_MODE = 0x04;

    static void
    renderPatch(
        const Patch *patch,
        const RendererConfiguration *renderOptions,
        const RadianceElementTable *radianceElements);

  public:
    /** The hierarchy view bound to the scene, or nullptr when its radiance method gives none */
    static const RadianceHierarchyView *hierarchyView(const Scene *scene);
    static const RadianceHierarchyView *hierarchyView(const RadianceElementTable *radianceElements);

    /** Top-level element of the patch in the hierarchy bound to the scene, or nullptr */
    static const Element *topLevelElement(const Scene *scene, const Patch *patch);
    static const Element *topLevelElement(const RadianceElementTable *radianceElements, const Patch *patch);

    static int renderMode(const RendererConfiguration *renderOptions);
    static void renderElementHierarchy(const RadianceHierarchyView *view, const Element *element, const RendererConfiguration *renderOptions);
    static void drawElement(const RadianceHierarchyView *view, const Element *element, int mode, const RendererConfiguration *renderOptions);
    static void renderScene(const Scene *scene, const RendererConfiguration *renderOptions, const GlutDebugState *debugState = nullptr);
};

#endif
