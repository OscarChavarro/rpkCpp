#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugTools.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugToolsKeyControl.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugToolsMouseControl.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugPatchHierarchy.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutHudConsole.h"
#include "vsdk/toolkit/render/opengl/RadianceHierarchyOpenGLRenderer.h"

#ifdef OPEN_GL_ENABLED

#ifdef __APPLE__
    #include <GLUT/glut.h>
#else
    #include <GL/glut.h>
    #include <GL/freeglut_ext.h>
#endif

#include <cstdio>

#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl/Opengl.h"

bool
GlutDebugTools::isElementInHierarchy(
    const RpkElement *hierarchyRoot,
    const RpkElement *candidateElement)
{
    if ( hierarchyRoot == nullptr || candidateElement == nullptr ) {
        return false;
    }
    if ( hierarchyRoot == candidateElement ) {
        return true;
    }
    if ( hierarchyRoot->getRegularSubElements() == nullptr ) {
        return false;
    }

    for ( int i = 0; i < 4; i++ ) {
        const RpkElement *child = hierarchyRoot->getRegularSubElements()[i];
        if ( child != nullptr && GlutDebugTools::isElementInHierarchy(child, candidateElement) ) {
            return true;
        }
    }
    return false;
}

void
GlutDebugTools::addInteractionsFromElementLevel(
    const RadianceHierarchyView *view,
    const RpkElement *element,
    int hierarchyLevel,
    java::ArrayList<RadianceHierarchyLink> *interactions)
{
    if ( view == nullptr || element == nullptr || interactions == nullptr ) {
        return;
    }

    if ( hierarchyLevel <= 0 || element->getRegularSubElements() == nullptr ) {
        for ( int i = 0; i < view->getNumberOfLinks(element); i++ ) {
            const RadianceHierarchyLink interaction = view->getLink(element, i);
            if ( interaction.getId() >= 0 && interaction.getReceiver() == element ) {
                GlutDebugTools::addInteractionIfNotPresent(interactions, interaction);
            }
        }
        return;
    }

    for ( int i = 0; i < 4; i++ ) {
        const RpkElement *child = element->getRegularSubElements()[i];
        if ( child != nullptr ) {
            GlutDebugTools::addInteractionsFromElementLevel(view, child, hierarchyLevel - 1, interactions);
        }
    }
}

GlutDebugTools *&
GlutDebugTools::activeGlutDebugToolsInstance() {
    static GlutDebugTools *activeInstance = nullptr;
    return activeInstance;
}

void
GlutDebugTools::resizeCallbackBridge(int newWidth, int newHeight) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->resizeCallback(newWidth, newHeight);
    }
}

void
GlutDebugTools::keypressCallbackBridge(unsigned char keyChar, int x, int y) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->keypressCallback(keyChar, x, y, Numeric::EPSILON);
    }
}

void
GlutDebugTools::extendedKeypressCallbackBridge(int keyCode, int x, int y) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->extendedKeypressCallback(keyCode, x, y);
    }
}

void
GlutDebugTools::mouseButtonCallbackBridge(int button, int state, int x, int y) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->mouseButtonCallback(button, state, x, y, Numeric::EPSILON);
    }
}

void
GlutDebugTools::mouseMotionCallbackBridge(int x, int y) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->mouseMotionCallback(x, y, Numeric::EPSILON);
    }
}

void
GlutDebugTools::drawCallbackBridge() {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->drawCallback(Numeric::EPSILON);
    }
}

void
GlutDebugTools::printElementHierarchyForPatchBridge(const Scene *scene, int patchIndex) {
    GlutDebugTools * const activeInstance = activeGlutDebugToolsInstance();
    if ( activeInstance != nullptr ) {
        activeInstance->printElementHierarchyForPatch(scene, patchIndex);
    }
}

GlutDebugTools::GlutDebugTools(const GlutDebugToolsModel &initialModel):
    model(initialModel),
    cachedPrimaryPatchIndex(-2),
    cachedSecondaryPatchIndex(-2),
    cachedPrimaryHierarchyLevel(-1),
    forcePrimaryPatchInteractionsRefresh(false),
    cachedInteractionsForPrimaryPatch(nullptr)
{
    model.selectedHierarchyLevel = GlutDebugPatchHierarchy::maxLevelAcrossScene(model.scene);
}

GlutDebugTools::~GlutDebugTools() {
    clearCachedPrimaryPatchInteractions();
}

void
GlutDebugTools::clearCachedPrimaryPatchInteractions() {
    if ( cachedInteractionsForPrimaryPatch != nullptr ) {
        delete cachedInteractionsForPrimaryPatch;
        cachedInteractionsForPrimaryPatch = nullptr;
    }
}

void
GlutDebugTools::addInteractionIfNotPresent(
    java::ArrayList<RadianceHierarchyLink> *interactions,
    const RadianceHierarchyLink &interaction)
{
    if ( interactions == nullptr ) {
        return;
    }

    for ( int i = 0; i < interactions->size(); i++ ) {
        if ( interactions->get(i).getId() == interaction.getId() ) {
            return;
        }
    }

    interactions->add(interaction);
}

java::ArrayList<RadianceHierarchyLink> *
GlutDebugTools::getInteractionsWherePatchParticipateAsSourceOrAsReceiver(
    const Patch *patch,
    const Patch *secondaryPatch,
    int selectedHierarchyLevel) const
{
    java::ArrayList<RadianceHierarchyLink> *interactions = new java::ArrayList<RadianceHierarchyLink>();
    if ( patch == nullptr ) {
        return interactions;
    }
    const RadianceHierarchyView *view = RadianceHierarchyOpenGLRenderer::hierarchyView(model.scene);
    const RpkElement *topLevelElement = RadianceHierarchyOpenGLRenderer::topLevelElement(model.scene, patch);
    if ( topLevelElement == nullptr ) {
        return interactions;
    }

    int clampedLevel = selectedHierarchyLevel;
    if ( clampedLevel < 0 ) {
        clampedLevel = 0;
    }
    const int maxLevel = GlutDebugPatchHierarchy::maxLevelFromElement(topLevelElement);
    if ( clampedLevel > maxLevel ) {
        clampedLevel = maxLevel;
    }

    GlutDebugTools::addInteractionsFromElementLevel(view, topLevelElement, clampedLevel, interactions);
    if ( secondaryPatch == nullptr ) {
        return interactions;
    }

    const RpkElement *secondaryTopLevelElement = RadianceHierarchyOpenGLRenderer::topLevelElement(model.scene, secondaryPatch);
    if ( secondaryTopLevelElement == nullptr ) {
        delete interactions;
        interactions = new java::ArrayList<RadianceHierarchyLink>();
        return interactions;
    }

    java::ArrayList<RadianceHierarchyLink> *filteredInteractions = new java::ArrayList<RadianceHierarchyLink>();
    for ( int i = 0; i < interactions->size(); i++ ) {
        const RadianceHierarchyLink interaction = interactions->get(i);
        if ( GlutDebugTools::isElementInHierarchy(secondaryTopLevelElement, interaction.getSource())
             || GlutDebugTools::isElementInHierarchy(secondaryTopLevelElement, interaction.getReceiver()) ) {
            GlutDebugTools::addInteractionIfNotPresent(filteredInteractions, interaction);
        }
    }

    delete interactions;
    return filteredInteractions;
}

void
GlutDebugTools::updateCachedPrimaryPatchInteractions(
    int selectedPatchIndex,
    int secondarySelectedPatchIndex,
    int selectedHierarchyLevel)
{
    if ( !forcePrimaryPatchInteractionsRefresh
         && selectedPatchIndex == cachedPrimaryPatchIndex
         && secondarySelectedPatchIndex == cachedSecondaryPatchIndex
         && selectedHierarchyLevel == cachedPrimaryHierarchyLevel ) {
        return;
    }
    forcePrimaryPatchInteractionsRefresh = false;

    cachedPrimaryPatchIndex = selectedPatchIndex;
    cachedSecondaryPatchIndex = secondarySelectedPatchIndex;
    cachedPrimaryHierarchyLevel = selectedHierarchyLevel;
    clearCachedPrimaryPatchInteractions();

    if ( selectedPatchIndex < 0
         || model.scene == nullptr
         || model.scene->patchList == nullptr
         || selectedPatchIndex >= model.scene->patchList->size() ) {
        return;
    }

    const Patch *secondaryPatch = nullptr;
    if ( secondarySelectedPatchIndex >= 0 && secondarySelectedPatchIndex < model.scene->patchList->size() ) {
        secondaryPatch = model.scene->patchList->get(secondarySelectedPatchIndex);
    }

    const Patch *selectedPatch = model.scene->patchList->get(selectedPatchIndex);
    cachedInteractionsForPrimaryPatch = getInteractionsWherePatchParticipateAsSourceOrAsReceiver(
        selectedPatch,
        secondaryPatch,
        selectedHierarchyLevel);
}

void
GlutDebugTools::resizeCallback(const int newWidth, const int newHeight) {
    if ( newWidth <= 0 || newHeight <= 0 ) {
        return;
    }
    model.width = newWidth;
    model.height = newHeight;
    if ( !model.fullScreen ) {
        model.windowedWidth = newWidth;
        model.windowedHeight = newHeight;
    }
}

void
GlutDebugTools::syncModelWindowSizeFromGlut() {
    const int currentWidth = glutGet(GLUT_WINDOW_WIDTH);
    const int currentHeight = glutGet(GLUT_WINDOW_HEIGHT);
    if ( currentWidth <= 0 || currentHeight <= 0 ) {
        return;
    }

    model.width = currentWidth;
    model.height = currentHeight;
    if ( !model.fullScreen ) {
        model.windowedWidth = currentWidth;
        model.windowedHeight = currentHeight;
    }
}

void
GlutDebugTools::syncCameraToViewport(double /*epsilon*/) const {
    if ( model.scene == nullptr || model.scene->camera == nullptr ) {
        return;
    }
    if ( model.width <= 0 || model.height <= 0 ) {
        return;
    }

    Camera *camera = model.scene->camera;
    if ( static_cast<int>(camera->getViewportXSize()) == model.width &&
         static_cast<int>(camera->getViewportYSize()) == model.height ) {
        return;
    }

    camera->updateViewportResize(model.width, model.height);
}

void
GlutDebugTools::printElementHierarchy(const RadianceHierarchyView *view, const RpkElement *element, int level) {
    switch ( level ) {
        case 0:
            break;
        case 1:
            java::System::out.printf("  - ");
            break;
        case 2:
            java::System::out.printf("    . ");
            break;
        default:
            java::System::out.printf("      (%d) ", level);
            for ( int i = 3; i < level; i++ ) {
                java::System::out.printf(" ");
            }
            java::System::out.printf("-> ");
            break;
    }
    const auto *sourceRadiance = element->getRadiance();
    const bool hasRadiance = sourceRadiance != nullptr;
    const ColorRgb radiance = hasRadiance
        ? ColorRgb(sourceRadiance->getR(), sourceRadiance->getG(), sourceRadiance->getB())
        : ColorRgb(0.0, 0.0, 0.0);
    const long int numberOfInteractions = view->getNumberOfLinks(element);

    if ( element->getRegularSubElements() == nullptr ) {
        if ( !hasRadiance ) {
            java::System::out.printf("Child element no radiance\n");
        } else {
            java::System::out.printf("Child element radiance <%0.4F, %0.4F, %0.4F>, interactions: %ld\n",
               radiance.getR(), radiance.getG(), radiance.getB(), numberOfInteractions);
        }
    } else {
        if ( !hasRadiance ) {
            java::System::out.printf("Container element no radiance\n");
        } else {
            java::System::out.printf("Container element radiance <%0.4F, %0.4F, %0.4F>, interactions: %ld\n",
               radiance.getR(), radiance.getG(), radiance.getB(), numberOfInteractions);
        }
        for ( int i = 0; i < 4; i++ ) {
            const RpkElement *child = element->getRegularSubElements()[i];
            if ( child != nullptr ) {
                printElementHierarchy(view, child, level + 1);
            }
        }
    }
}

void
GlutDebugTools::printElementHierarchyForPatch(const Scene *scene, int patchIndex) {
    java::System::out.printf("================================================================================\n");
    if ( patchIndex < 0 || scene->patchList == nullptr || patchIndex >= scene->patchList->size() ) {
        return;
    }
    const Patch *patch = scene->patchList->get(patchIndex);
    const RpkElement *element = RadianceHierarchyOpenGLRenderer::topLevelElement(scene, patch);
    if ( element == nullptr ) {
        return;
    }
    java::System::out.printf("Element hierarchy for patch[%d] %d\n", patchIndex, patch->getId());
    printElementHierarchy(RadianceHierarchyOpenGLRenderer::hierarchyView(scene), element, 0);
}

void
GlutDebugTools::keypressCallback(unsigned char keyChar, int /*x*/, int /*y*/, double epsilon) {
    if ( keyChar == ESCAPE_KEY ) {
        GlutDebugTools::leaveGlutGui();
        return;
    }
    if ( GlutDebugToolsKeyControl::handleKeypress(
             keyChar,
             model,
             printElementHierarchyForPatchBridge,
             epsilon) ) {
        if ( keyChar == ' ' ) {
            forcePrimaryPatchInteractionsRefresh = true;
        }
        glutPostRedisplay();
    }
}

void
GlutDebugTools::extendedKeypressCallback(int keyCode, int /*x*/, int /*y*/) {
    if ( GlutDebugToolsKeyControl::handleExtendedKeypress(keyCode, model) ) {
        glutPostRedisplay();
    }
}

void
GlutDebugTools::mouseButtonCallback(int button, int state, int x, int y, double epsilon) {
    syncModelWindowSizeFromGlut();
    syncCameraToViewport(epsilon);
    if ( GlutDebugToolsMouseControl::handleMouseButton(button, state, x, y, model, epsilon) ) {
        glutPostRedisplay();
    }
}

void
GlutDebugTools::mouseMotionCallback(int x, int y, double epsilon) {
    syncModelWindowSizeFromGlut();
    syncCameraToViewport(epsilon);
    if ( GlutDebugToolsMouseControl::handleMouseMotion(x, y, model, epsilon) ) {
        glutPostRedisplay();
    }
}

void
GlutDebugTools::drawCallback(double epsilon) {
    if ( model.scene == nullptr || model.renderOptions == nullptr ) {
        return;
    }

    syncModelWindowSizeFromGlut();
    syncCameraToViewport(epsilon);

    if ( model.fullScreen != model.fullScreenApplied ) {
        if ( model.fullScreen ) {
            glutFullScreen();
            model.fullScreenApplied = true;
        } else {
            glutPositionWindow(0, 0);
            glutReshapeWindow(model.windowedWidth, model.windowedHeight);
            model.fullScreenApplied = false;
        }
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    glViewport(0, 0, model.width, model.height);

    int totalElements = 0;
    int selectedPatchIndex = -1;
    int secondarySelectedPatchIndex = -1;
    if ( model.debugState != nullptr ) {
        selectedPatchIndex = model.debugState->primarySelectedPatch;
        secondarySelectedPatchIndex = model.debugState->selectedSelectedPatch;
    }
    if ( selectedPatchIndex < -1 ) {
        selectedPatchIndex = -1;
    }
    if ( secondarySelectedPatchIndex < -1 ) {
        secondarySelectedPatchIndex = -1;
    }
    if ( model.scene->patchList != nullptr ) {
        totalElements = model.scene->patchList->size();
        if ( selectedPatchIndex >= totalElements ) {
            selectedPatchIndex = totalElements - 1;
        }
        if ( secondarySelectedPatchIndex >= totalElements ) {
            secondarySelectedPatchIndex = totalElements - 1;
        }
        if ( totalElements <= 0 ) {
            selectedPatchIndex = -1;
            secondarySelectedPatchIndex = -1;
        }
    }
    updateCachedPrimaryPatchInteractions(
        selectedPatchIndex,
        secondarySelectedPatchIndex,
        model.selectedHierarchyLevel);

    if ( model.mode == GlutDebugMode::RADIANCE_SCENE ) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINES);
        Opengl::openGlRenderScene(
            model.scene,
            model.radianceMethod,
            model.toneMapOptions,
            model.renderOptions,
            epsilon,
            model.debugState);
    } else if ( model.mode == GlutDebugMode::ELEMENT_HIERARCHY ) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        Opengl::openGlRenderSetCamera(model.scene->camera, model.scene->geometryList, epsilon);
        glPushMatrix();
        Opengl::openGlApplyDebugSceneRotation(model.scene, model.debugState, epsilon);
        GlutDebugPatchHierarchy::renderSelectedPatchAtLevel(
            model.scene,
            model.renderOptions,
            selectedPatchIndex,
            secondarySelectedPatchIndex,
            model.selectedHierarchyLevel,
            cachedInteractionsForPrimaryPatch,
            epsilon);
        GlutDebugPatchHierarchy::renderSecondarySelectedPatchMarker(
            model.scene,
            model.renderOptions,
            secondarySelectedPatchIndex,
            model.selectedHierarchyLevel);
        GlutDebugPatchHierarchy::renderInteractingPatchesAtLevelIfNoSecondary(
            model.scene,
            model.renderOptions,
            selectedPatchIndex,
            secondarySelectedPatchIndex,
            model.selectedHierarchyLevel,
            cachedInteractionsForPrimaryPatch);
        GlutDebugPatchHierarchy::renderInteractionBetweenSelected(
            model.scene,
            selectedPatchIndex,
            secondarySelectedPatchIndex,
            cachedInteractionsForPrimaryPatch);
        glPopMatrix();
    }

    char hudModeText[256];
    std::snprintf(
        hudModeText,
        sizeof(hudModeText),
        "MODE: %s [m]",
        GlutDebugModeTools::modeName(model.mode));
    GlutHudConsole::printTextLine(hudModeText, 0, 0, model.width, model.height);

    char hudSelectedElementText[256];
    if ( selectedPatchIndex >= 0 ) {
        std::snprintf(
            hudSelectedElementText,
            sizeof(hudSelectedElementText),
            "Element %d/%d [1, 2, mouse click]",
            selectedPatchIndex + 1,
            totalElements);
    } else {
        std::snprintf(
            hudSelectedElementText,
            sizeof(hudSelectedElementText),
            "Element none/%d [1, 2, mouse click]",
            totalElements);
    }
    GlutHudConsole::printTextLine(hudSelectedElementText, 0, 1, model.width, model.height);

    if ( model.mode == GlutDebugMode::ELEMENT_HIERARCHY ) {
        char hudSecondarySelectedElementText[256];
        if ( secondarySelectedPatchIndex >= 0 ) {
            std::snprintf(
                hudSecondarySelectedElementText,
                sizeof(hudSecondarySelectedElementText),
                "Secondary element %d/%d [5, 6, shift-click]",
                secondarySelectedPatchIndex + 1,
                totalElements);
        } else {
            std::snprintf(
                hudSecondarySelectedElementText,
                sizeof(hudSecondarySelectedElementText),
                "Secondary element none/%d [5, 6, shift-click]",
                totalElements);
        }
        GlutHudConsole::printTextLine(hudSecondarySelectedElementText, 0, 2, model.width, model.height);

        int maxHierarchyLevel = 0;
        if ( selectedPatchIndex >= 0 && model.scene != nullptr ) {
            maxHierarchyLevel = GlutDebugPatchHierarchy::maxLevelForSelectedPatch(
                model.scene,
                selectedPatchIndex);
        }

        int currentHierarchyLevel = model.selectedHierarchyLevel;
        if ( currentHierarchyLevel < 0 ) {
            currentHierarchyLevel = 0;
        }
        if ( currentHierarchyLevel > maxHierarchyLevel ) {
            currentHierarchyLevel = maxHierarchyLevel;
        }

        char currentLevelLabel[32];
        if ( selectedPatchIndex < 0 ) {
            std::snprintf(currentLevelLabel, sizeof(currentLevelLabel), "none");
        } else if ( currentHierarchyLevel == 0 ) {
            std::snprintf(currentLevelLabel, sizeof(currentLevelLabel), "base");
        } else {
            std::snprintf(currentLevelLabel, sizeof(currentLevelLabel), "%d", currentHierarchyLevel);
        }

        char hudSubdivisionText[256];
        std::snprintf(
            hudSubdivisionText,
            sizeof(hudSubdivisionText),
            "Patch subdivision level: %s/%d",
            currentLevelLabel,
            maxHierarchyLevel);
        GlutHudConsole::printTextLine(hudSubdivisionText, 0, 3, model.width, model.height);

        int primaryInteractionCount = 0;
        if ( selectedPatchIndex >= 0 && cachedInteractionsForPrimaryPatch != nullptr ) {
            primaryInteractionCount = cachedInteractionsForPrimaryPatch->size();
        }

        char hudPrimaryInteractionsText[256];
        if ( selectedPatchIndex >= 0 ) {
            std::snprintf(
                hudPrimaryInteractionsText,
                sizeof(hudPrimaryInteractionsText),
                "Primary element Iteration: %d",
                primaryInteractionCount);
        } else {
            std::snprintf(
                hudPrimaryInteractionsText,
                sizeof(hudPrimaryInteractionsText),
                "Primary element Iteration: none");
        }
        GlutHudConsole::printTextLine(hudPrimaryInteractionsText, 0, 4, model.width, model.height);
    }

    glutSwapBuffers();
}

/**
Ends the GUI: glutMainLoop returns and executeGlutGui returns to its caller,
which owns the application state and decides how the program ends. Apple GLUT
cannot leave glutMainLoop, so there the process ends here
*/
void
GlutDebugTools::leaveGlutGui() {
#ifdef __APPLE__
    java::System::exit(0);
#else
    glutLeaveMainLoop();
#endif
}

/**
Runs the GUI until the escape key is pressed or the window is closed, then
returns (except with Apple GLUT, see leaveGlutGui)
*/
void
GlutDebugTools::executeGlutGui(const char *programName, const WindowSystemOptions &windowOptions) {
    model.fullScreenApplied = false;

    activeGlutDebugToolsInstance() = this;

    // GLUT reads -display and -iconic itself; the size, place and title are
    // set below
    char *arguments[5];
    int count = 0;
    arguments[count++] = const_cast<char *>(programName);
    if ( windowOptions.isDisplayGiven() ) {
        arguments[count++] = const_cast<char *>("-display");
        arguments[count++] = const_cast<char *>(windowOptions.getDisplayName().c_str());
    }
    if ( windowOptions.isIconic() ) {
        arguments[count++] = const_cast<char *>("-iconic");
    }
    arguments[count] = nullptr;
    glutInit(&count, arguments);
#ifndef __APPLE__
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
#endif
    model.width = windowOptions.getWindowWidth();
    model.height = windowOptions.getWindowHeight();
    const WindowGeometry &geometry = windowOptions.getGeometry();
    int x = 0;
    int y = 0;
    if ( geometry.isPositionGiven() ) {
        x = geometry.resolveX(glutGet(GLUT_SCREEN_WIDTH), model.width, 0);
        y = geometry.resolveY(glutGet(GLUT_SCREEN_HEIGHT), model.height, 0);
    }
    glutInitWindowPosition(x, y);
    glutInitWindowSize(model.width, model.height);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    int windowHandle = glutCreateWindow(windowOptions.getTitle().c_str());
    if ( windowHandle == GL_FALSE ) {
        java::System::out.printf("ERROR: Can not open GLUT window, check OpenGL/GLUT setup.\n");
        java::System::exit(1);
    }

    glutReshapeFunc(resizeCallbackBridge);
    glutKeyboardFunc(keypressCallbackBridge);
    glutSpecialFunc(extendedKeypressCallbackBridge);
    glutMouseFunc(mouseButtonCallbackBridge);
    glutMotionFunc(mouseMotionCallbackBridge);
    glutDisplayFunc(drawCallbackBridge);
    glutMainLoop();

    activeGlutDebugToolsInstance() = nullptr;
}

#endif
