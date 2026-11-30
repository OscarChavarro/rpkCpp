#ifndef __GLUT_DEBUG_PATCH_HIERARCHY__
#define __GLUT_DEBUG_PATCH_HIERARCHY__

#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Element.h"
#include "vsdk/toolkit/scene/RadianceHierarchyLink.h"
#include "vsdk/toolkit/scene/RadianceHierarchyView.h"
#include "vsdk/toolkit/scene/Scene.h"

class GlutDebugPatchHierarchy final {
  public:
    static int maxLevelForSelectedPatch(const Scene *scene, int patchIndex);
    static int maxLevelAcrossScene(const Scene *scene);
    static int maxLevelFromElement(const Element *element);

    static void renderSelectedPatchAtLevel(
        const Scene *scene,
        const RendererConfiguration *renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        int hierarchyLevel,
        const java::ArrayList<RadianceHierarchyLink> *interactionsToRender,
        double epsilon);
    static void renderInteractionBetweenSelected(
        const Scene *scene,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        const java::ArrayList<RadianceHierarchyLink> *interactionsToRender);
    static void renderInteractingPatchesAtLevelIfNoSecondary(
        const Scene *scene,
        const RendererConfiguration *renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        int hierarchyLevel,
        const java::ArrayList<RadianceHierarchyLink> *interactionsToRender);
    static void renderSecondarySelectedPatchMarker(
        const Scene *scene,
        const RendererConfiguration *renderOptions,
        int secondaryPatchIndex,
        int hierarchyLevel);

  private:
    static constexpr double GRAY_DARKEN_FACTOR = 0.42;
    static constexpr double GRAY_CONTRAST_GAMMA = 1.20;
    static constexpr double OUTLINE_MIN_GRAY = 0.05;
    static constexpr double OUTLINE_FROM_SURFACE_FACTOR = 0.65;

    static double clamp01(double value);
    static double toneMappedGrayAndDarkened(double value01);
    static int clampLevel(int level, int maxLevel);
    static void renderNonSelectedPatchesGray(
        const Scene *scene,
        const RendererConfiguration *renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        const java::ArrayList<RadianceHierarchyLink> *interactionsToRender);
    static void renderElementGray(const RadianceHierarchyView *view, const Element *element, const RendererConfiguration *renderOptions);
    static const Element *selectedPatchRoot(const Scene *scene, int patchIndex);
    static void renderElementAtLevel(const RadianceHierarchyView *view, const Element *element, int hierarchyLevel, const RendererConfiguration *renderOptions);
    static void drawCenterMark(
        const Vector3Dd &center,
        double radius,
        int sides,
        const Vector3Dd &axisU,
        const Vector3Dd &axisV,
        const RendererConfiguration *renderOptions,
        double epsilon);
    static void drawGradientLine(
        const Vector3Dd &start,
        const Vector3Dd &end);
    static void drawSelectedPatchCenterMarker(const RadianceHierarchyView *view, const Element *topLevelElement, const RendererConfiguration *renderOptions, double epsilon);
    static void drawInteractions(const RadianceHierarchyView *view, const java::ArrayList<RadianceHierarchyLink> *interactionsToRender);
    static void addPatchIfNotPresent(
        java::ArrayList<const Patch *> *patches,
        const Patch *patch);
    static void drawSecondarySelectedPatchMarker(
        const RadianceHierarchyView *view,
        const Element *topLevelElement,
        const RendererConfiguration *renderOptions,
        int hierarchyLevel);
};

#endif
