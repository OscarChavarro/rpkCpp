#ifndef __GLUT_DEBUG_TOOLS__
#define __GLUT_DEBUG_TOOLS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkElement.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugToolsModel.h"
#include "vsdk/toolkit/scene/RadianceHierarchyLink.h"
#include "vsdk/toolkit/scene/RadianceHierarchyView.h"
#include "vsdk/toolkit/scene/Scene.h"

class GlutDebugTools final {
  private:
    static constexpr unsigned char ESCAPE_KEY = 27;
    GlutDebugToolsModel model;
    int cachedPrimaryPatchIndex;
    int cachedSecondaryPatchIndex;
    int cachedPrimaryHierarchyLevel;
    bool forcePrimaryPatchInteractionsRefresh;
    java::ArrayList<RadianceHierarchyLink> *cachedInteractionsForPrimaryPatch;

    void resizeCallback(int newWidth, int newHeight);
    void keypressCallback(unsigned char keyChar, int x, int y, double epsilon);
    void extendedKeypressCallback(int keyCode, int x, int y);
    void mouseButtonCallback(int button, int state, int x, int y, double epsilon);
    void mouseMotionCallback(int x, int y, double epsilon);
    void drawCallback(double epsilon);
    void printElementHierarchyForPatch(const Scene *scene, int patchIndex);
    void clearCachedPrimaryPatchInteractions();
    void updateCachedPrimaryPatchInteractions(
        int selectedPatchIndex,
        int secondarySelectedPatchIndex,
        int selectedHierarchyLevel);
    static void addInteractionIfNotPresent(
        java::ArrayList<RadianceHierarchyLink> *interactions,
        const RadianceHierarchyLink &interaction);
    java::ArrayList<RadianceHierarchyLink> *getInteractionsWherePatchParticipateAsSourceOrAsReceiver(
        const Patch *patch,
        const Patch *secondaryPatch,
        int selectedHierarchyLevel) const;

    static GlutDebugTools *&activeGlutDebugToolsInstance();
    static void resizeCallbackBridge(int newWidth, int newHeight);
    static void keypressCallbackBridge(unsigned char keyChar, int x, int y);
    static void extendedKeypressCallbackBridge(int keyCode, int x, int y);
    static void mouseButtonCallbackBridge(int button, int state, int x, int y);
    static void mouseMotionCallbackBridge(int x, int y);
    static void drawCallbackBridge();
    static void leaveGlutGui();
    static void printElementHierarchyForPatchBridge(const Scene *scene, int patchIndex);
    static bool isElementInHierarchy(
        const RpkElement *hierarchyRoot,
        const RpkElement *candidateElement);
    static void addInteractionsFromElementLevel(
        const RadianceHierarchyView *view,
        const RpkElement *element,
        int hierarchyLevel,
        java::ArrayList<RadianceHierarchyLink> *interactions);

    void syncModelWindowSizeFromGlut();
    void syncCameraToViewport(double epsilon) const;
    static void printElementHierarchy(const RadianceHierarchyView *view, const RpkElement *element, int level);

  public:
    explicit GlutDebugTools(const GlutDebugToolsModel &initialModel);
    ~GlutDebugTools();

    /**
    @param programName the name GLUT reports in its messages
    @param windowOptions the window system options of the command line
    */
    void executeGlutGui(const char *programName, const WindowSystemOptions &windowOptions);
};

#endif
