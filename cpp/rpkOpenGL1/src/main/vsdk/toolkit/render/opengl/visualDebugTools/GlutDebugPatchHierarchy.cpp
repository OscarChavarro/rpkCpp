#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugPatchHierarchy.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl/RadianceHierarchyOpenGLRenderer.h"
#include "vsdk/toolkit/render/opengl/Opengl.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

#ifdef __APPLE__
    #include <OpenGL/gl.h>
#else
    #include <GL/gl.h>
#endif

double
GlutDebugPatchHierarchy::clamp01(double value) {
    if ( value < 0.0 ) {
        return 0.0;
    }
    if ( value > 1.0 ) {
        return 1.0;
    }
    return value;
}

void
GlutDebugPatchHierarchy::addPatchIfNotPresent(
    java::ArrayList<const Patch *> *patches,
    const Patch *patch)
{
    if ( patches == nullptr || patch == nullptr ) {
        return;
    }

    for ( int i = 0; i < patches->size(); i++ ) {
        if ( patches->get(i) == patch ) {
            return;
        }
    }
    patches->add(patch);
}

double
GlutDebugPatchHierarchy::toneMappedGrayAndDarkened(double value01) {
    double adjusted = GlutDebugPatchHierarchy::clamp01(value01);
    adjusted = static_cast<double>(java::Math::pow(adjusted, GlutDebugPatchHierarchy::GRAY_CONTRAST_GAMMA));
    adjusted *= GlutDebugPatchHierarchy::GRAY_DARKEN_FACTOR;
    return GlutDebugPatchHierarchy::clamp01(adjusted);
}

int
GlutDebugPatchHierarchy::clampLevel(int level, int maxLevel) {
    if ( level < 0 ) {
        return 0;
    }
    return level > maxLevel ? maxLevel : level;
}

const RpkElement *
GlutDebugPatchHierarchy::selectedPatchRoot(const Scene *scene, int patchIndex) {
    if ( scene == nullptr || scene->patchList == nullptr ) {
        return nullptr;
    }
    if ( patchIndex < 0 || patchIndex >= scene->patchList->size() ) {
        return nullptr;
    }

    return RadianceHierarchyOpenGLRenderer::topLevelElement(scene, scene->patchList->get(patchIndex));
}

int
GlutDebugPatchHierarchy::maxLevelFromElement(const RpkElement *element) {
    if ( element == nullptr || element->getRegularSubElements() == nullptr ) {
        return 0;
    }

    int maxDepth = 0;
    for ( int i = 0; i < 4; i++ ) {
        const RpkElement *child = element->getRegularSubElements()[i];
        if ( child == nullptr ) {
            continue;
        }
        const int childDepth = 1 + maxLevelFromElement(child);
        if ( childDepth > maxDepth ) {
            maxDepth = childDepth;
        }
    }
    return maxDepth;
}

void
GlutDebugPatchHierarchy::renderElementGray(
    const RadianceHierarchyView *view,
    const RpkElement *element,
    const RpkConfiguration *renderOptions)
{
    if ( view == nullptr || element == nullptr || renderOptions == nullptr ) {
        return;
    }
    const ToneMappingContext *toneMapOptions = view->getToneMapping();
    if ( toneMapOptions == nullptr ) {
        return;
    }
    if ( element->isCluster() ) {
        return;
    }

    Vector3Dd vertices[8];
    const int numberOfVertices = view->getVertices(element, vertices);
    if ( numberOfVertices < 3 ) {
        return;
    }

    double grayValue = OUTLINE_MIN_GRAY;

    if ( renderOptions->getRendererConfiguration()->isSurfacesSet() ) {
        const ColorRgb radianceSample = view->getDisplayRadiance(element);

        const ColorRgb rgbColor = ToneMap::radianceToRgb(radianceSample, *toneMapOptions);
        grayValue = toneMappedGrayAndDarkened(toneMapOptions->getColorSpace().spectrumLuminance(rgbColor.getR(), rgbColor.getG(), rgbColor.getB()));
        glColor3d(grayValue, grayValue, grayValue);
        Opengl::openGlRenderPolygonFlat(numberOfVertices, vertices);
    }

    double outlineGray = grayValue;
    if ( renderOptions->getRendererConfiguration()->isSurfacesSet() ) {
        outlineGray *= OUTLINE_FROM_SURFACE_FACTOR;
    } else {
        outlineGray = toneMappedGrayAndDarkened(toneMapOptions->getColorSpace().spectrumLuminance(
            renderOptions->getRendererConfiguration()->getWireColor().getR(),
            renderOptions->getRendererConfiguration()->getWireColor().getG(),
            renderOptions->getRendererConfiguration()->getWireColor().getB()));
    }
    outlineGray = clamp01(outlineGray);
    if ( outlineGray < OUTLINE_MIN_GRAY ) {
        outlineGray = OUTLINE_MIN_GRAY;
    }

    glColor3d(outlineGray, outlineGray, outlineGray);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const int nextIndex = (i + 1) % numberOfVertices;
        Opengl::openGlRenderLine(&vertices[i], &vertices[nextIndex]);
    }
}

void
GlutDebugPatchHierarchy::renderNonSelectedPatchesGray(
    const Scene *scene,
    const RpkConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    const java::ArrayList<RadianceHierarchyLink> *interactionsToRender)
{
    const RadianceHierarchyView *view = RadianceHierarchyOpenGLRenderer::hierarchyView(scene);
    if ( view == nullptr || renderOptions == nullptr || scene->patchList == nullptr ) {
        return;
    }

    const Patch *primaryPatch = nullptr;
    if ( primaryPatchIndex >= 0 && primaryPatchIndex < scene->patchList->size() ) {
        primaryPatch = scene->patchList->get(primaryPatchIndex);
    }

    for ( int patchIndex = 0; patchIndex < scene->patchList->size(); patchIndex++ ) {
        if ( patchIndex == primaryPatchIndex || patchIndex == secondaryPatchIndex ) {
            continue;
        }

        const Patch *patch = scene->patchList->get(patchIndex);
        const RpkElement *element = RadianceHierarchyOpenGLRenderer::topLevelElement(scene, patch);
        if ( element == nullptr ) {
            continue;
        }

        if ( secondaryPatchIndex < 0 && interactionsToRender != nullptr ) {
            bool isInteractingWithPrimary = false;
            for ( int i = 0; i < interactionsToRender->size(); i++ ) {
                const RadianceHierarchyLink interaction = interactionsToRender->get(i);
                const Patch *sourcePatch =
                    interaction.getSource() == nullptr ? nullptr : view->getPatch(interaction.getSource());
                const Patch *receiverPatch =
                    interaction.getReceiver() == nullptr ? nullptr : view->getPatch(interaction.getReceiver());

                const bool isPrimaryInteraction =
                    sourcePatch == primaryPatch || receiverPatch == primaryPatch;
                const bool isCurrentPatchInteraction =
                    sourcePatch == patch || receiverPatch == patch;

                if ( isPrimaryInteraction && isCurrentPatchInteraction ) {
                    isInteractingWithPrimary = true;
                    break;
                }
            }
            if ( isInteractingWithPrimary ) {
                continue;
            }
        }

        renderElementGray(view, element, renderOptions);
    }
}

void
GlutDebugPatchHierarchy::renderElementAtLevel(
    const RadianceHierarchyView *view,
    const RpkElement *element,
    int hierarchyLevel,
    const RpkConfiguration *renderOptions)
{
    if ( view == nullptr || element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( hierarchyLevel <= 0 || element->getRegularSubElements() == nullptr ) {
        RadianceHierarchyOpenGLRenderer::drawElement(view, element, RadianceHierarchyOpenGLRenderer::renderMode(renderOptions), renderOptions);
        return;
    }

    for ( int i = 0; i < 4; i++ ) {
        const RpkElement *child = element->getRegularSubElements()[i];
        if ( child != nullptr ) {
            renderElementAtLevel(view, child, hierarchyLevel - 1, renderOptions);
        }
    }
}

void
GlutDebugPatchHierarchy::drawCenterMark(
    const Vector3Dd &center,
    double radius,
    int sides,
    const Vector3Dd &axisU,
    const Vector3Dd &axisV,
    const RpkConfiguration *renderOptions,
    double epsilon)
{
    if ( renderOptions == nullptr || sides < 3 || radius < epsilon ) {
        return;
    }

    const ColorRgb yellow(1.0, 1.0, 0.0);
    Opengl::openGlRenderSetColor(&yellow, renderOptions);

    constexpr double TWO_PI = 6.28318530717958647692;
    Vector3Dd firstVertex;
    Vector3Dd previousVertex;
    for ( int i = 0; i < sides; i++ ) {
        const double angle = TWO_PI * static_cast<double>(i) / static_cast<double>(sides);
        const double u = radius * java::Math::cos(angle);
        const double v = radius * java::Math::sin(angle);

        Vector3Dd currentVertex;
        currentVertex = center.add(axisU.multiply(u)).add(axisV.multiply(v));

        if ( i == 0 ) {
            firstVertex = currentVertex;
        } else {
            Opengl::openGlRenderLine(&previousVertex, &currentVertex);
        }
        previousVertex = currentVertex;
    }
    Opengl::openGlRenderLine(&previousVertex, &firstVertex);
}

void
GlutDebugPatchHierarchy::drawSelectedPatchCenterMarker(
    const RadianceHierarchyView *view,
    const RpkElement *topLevelElement,
    const RpkConfiguration *renderOptions,
    double epsilon)
{
    if ( view == nullptr || topLevelElement == nullptr || renderOptions == nullptr ) {
        return;
    }

    Vector3Dd vertices[8];
    const int numberOfVertices = view->getVertices(topLevelElement, vertices);
    if ( numberOfVertices < 3 ) {
        return;
    }

    Vector3Dd axisU;
    axisU = vertices[1].subtract(vertices[0]);
    if ( axisU.lengthSquared() < epsilon ) {
        axisU = vertices[2].subtract(vertices[0]);
    }
    if ( axisU.lengthSquared() < epsilon ) {
        axisU = Vector3Dd(1.0, 0.0, 0.0);
    } else {
        axisU = axisU.normalized(epsilon);
    }

    Vector3Dd normal;
    const Patch *patch = view->getPatch(topLevelElement);
    if ( patch != nullptr ) {
        normal = patch->getNormal();
    } else {
        Vector3Dd edgeA;
        Vector3Dd edgeB;
        edgeA = vertices[1].subtract(vertices[0]);
        edgeB = vertices[2].subtract(vertices[0]);
        normal = edgeA.crossProduct(edgeB);
    }
    if ( normal.lengthSquared() < epsilon ) {
        normal = Vector3Dd(0.0, 0.0, 1.0);
    } else {
        normal = normal.normalized(epsilon);
    }

    Vector3Dd axisV;
    axisV = normal.crossProduct(axisU);
    if ( axisV.lengthSquared() < epsilon ) {
        axisV = Vector3Dd(0.0, 1.0, 0.0);
    } else {
        axisV = axisV.normalized(epsilon);
    }

    double averageEdgeSize = 0.0;
    for ( int i = 0; i < numberOfVertices; i++ ) {
        const int nextIndex = (i + 1) % numberOfVertices;
        averageEdgeSize += vertices[i].distance(vertices[nextIndex]);
    }
    averageEdgeSize /= static_cast<double>(numberOfVertices);
    if ( averageEdgeSize < epsilon ) {
        averageEdgeSize = 0.1;
    }

    const double radius = 0.08 * averageEdgeSize;
    const Vector3Dd center = view->getMidPoint(topLevelElement);
    drawCenterMark(center, radius, 8, axisU, axisV, renderOptions, epsilon);
}

void
GlutDebugPatchHierarchy::drawGradientLine(
    const Vector3Dd &start,
    const Vector3Dd &end)
{
    glBegin(GL_LINES);
    glColor3d(0.5, 0.5, 0.5);
    glVertex3d(start.x(), start.y(), start.z());
    glColor3d(1.0, 1.0, 1.0);
    glVertex3d(end.x(), end.y(), end.z());
    glEnd();
}

void
GlutDebugPatchHierarchy::drawInteractions(
    const RadianceHierarchyView *view,
    const java::ArrayList<RadianceHierarchyLink> *interactionsToRender)
{
    if ( view == nullptr || interactionsToRender == nullptr ) {
        return;
    }

    GLint previousShadeModel = GL_FLAT;
    glGetIntegerv(GL_SHADE_MODEL, &previousShadeModel);
    glShadeModel(GL_SMOOTH);

    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glLineWidth(2.0);

    for ( int i = 0; i < interactionsToRender->size(); i++ ) {
        const RadianceHierarchyLink interaction = interactionsToRender->get(i);
        if ( interaction.isEmpty() ) {
            continue;
        }

        GlutDebugPatchHierarchy::drawGradientLine(
            view->getMidPoint(interaction.getSource()),
            view->getMidPoint(interaction.getReceiver()));
    }

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glShadeModel(previousShadeModel);
}

void
GlutDebugPatchHierarchy::renderInteractionBetweenSelected(
    const Scene *scene,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    const java::ArrayList<RadianceHierarchyLink> *interactionsToRender)
{
    (void)secondaryPatchIndex;
    if ( scene == nullptr ) {
        return;
    }
    if ( primaryPatchIndex < 0 ) {
        return;
    }
    drawInteractions(RadianceHierarchyOpenGLRenderer::hierarchyView(scene), interactionsToRender);
}

void
GlutDebugPatchHierarchy::renderInteractingPatchesAtLevelIfNoSecondary(
    const Scene *scene,
    const RpkConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    int hierarchyLevel,
    const java::ArrayList<RadianceHierarchyLink> *interactionsToRender)
{
    const RadianceHierarchyView *view = RadianceHierarchyOpenGLRenderer::hierarchyView(scene);
    if ( view == nullptr || renderOptions == nullptr || interactionsToRender == nullptr ) {
        return;
    }
    if ( scene->patchList == nullptr || primaryPatchIndex < 0 || primaryPatchIndex >= scene->patchList->size() ) {
        return;
    }
    if ( secondaryPatchIndex >= 0 ) {
        return;
    }

    const Patch *primaryPatch = scene->patchList->get(primaryPatchIndex);
    if ( primaryPatch == nullptr ) {
        return;
    }

    java::ArrayList<const Patch *> interactingPatches;
    for ( int i = 0; i < interactionsToRender->size(); i++ ) {
        const RadianceHierarchyLink interaction = interactionsToRender->get(i);
        const Patch *sourcePatch =
            interaction.getSource() == nullptr ? nullptr : view->getPatch(interaction.getSource());
        const Patch *receiverPatch =
            interaction.getReceiver() == nullptr ? nullptr : view->getPatch(interaction.getReceiver());

        if ( sourcePatch != primaryPatch ) {
            GlutDebugPatchHierarchy::addPatchIfNotPresent(&interactingPatches, sourcePatch);
        }
        if ( receiverPatch != primaryPatch ) {
            GlutDebugPatchHierarchy::addPatchIfNotPresent(&interactingPatches, receiverPatch);
        }
    }

    if ( interactingPatches.size() <= 0 ) {
        return;
    }

    RpkConfiguration interactingRenderOptions = *renderOptions;
    interactingRenderOptions.getRendererConfiguration()->setSurfaces(true);
    interactingRenderOptions.getRendererConfiguration()->setWires(true);
    interactingRenderOptions.getRendererConfiguration()->setWireColor({1.0, 1.0, 0.0});

    GLint previousDepthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glDepthFunc(GL_LEQUAL);
    glLineWidth(2.0);

    for ( int i = 0; i < interactingPatches.size(); i++ ) {
        const RpkElement *topLevelElement = RadianceHierarchyOpenGLRenderer::topLevelElement(scene, interactingPatches.get(i));
        if ( topLevelElement == nullptr || topLevelElement->isCluster() ) {
            continue;
        }

        const int maxLevel = maxLevelFromElement(topLevelElement);
        const int clampedLevel = clampLevel(hierarchyLevel, maxLevel);
        renderElementAtLevel(view, topLevelElement, clampedLevel, &interactingRenderOptions);
    }

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glDepthFunc(previousDepthFunc);
}

void
GlutDebugPatchHierarchy::drawSecondarySelectedPatchMarker(
    const RadianceHierarchyView *view,
    const RpkElement *topLevelElement,
    const RpkConfiguration *renderOptions,
    int hierarchyLevel)
{
    if ( topLevelElement == nullptr || renderOptions == nullptr || topLevelElement->isCluster() ) {
        return;
    }

    const int maxLevel = maxLevelFromElement(topLevelElement);
    const int secondaryHierarchyLevel = clampLevel(hierarchyLevel, maxLevel);

    RpkConfiguration secondaryRenderOptions = *renderOptions;
    secondaryRenderOptions.getRendererConfiguration()->setSurfaces(true);
    secondaryRenderOptions.getRendererConfiguration()->setWires(true);
    secondaryRenderOptions.getRendererConfiguration()->setWireColor({1.0, 1.0, 0.0});

    GLint previousDepthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glDepthFunc(GL_LEQUAL);
    glLineWidth(2.0);

    renderElementAtLevel(view, topLevelElement, secondaryHierarchyLevel, &secondaryRenderOptions);

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glDepthFunc(previousDepthFunc);
}

int
GlutDebugPatchHierarchy::maxLevelForSelectedPatch(const Scene *scene, int patchIndex) {
    const RpkElement *topLevelElement = selectedPatchRoot(scene, patchIndex);
    return maxLevelFromElement(topLevelElement);
}

int
GlutDebugPatchHierarchy::maxLevelAcrossScene(const Scene *scene) {
    if ( scene == nullptr || scene->patchList == nullptr ) {
        return 0;
    }

    int maxLevel = 0;
    for ( int patchIndex = 0; patchIndex < scene->patchList->size(); patchIndex++ ) {
        const RpkElement *topLevelElement = selectedPatchRoot(scene, patchIndex);
        const int patchMaxLevel = maxLevelFromElement(topLevelElement);
        if ( patchMaxLevel > maxLevel ) {
            maxLevel = patchMaxLevel;
        }
    }
    return maxLevel;
}

void
GlutDebugPatchHierarchy::renderSelectedPatchAtLevel(
    const Scene *scene,
    const RpkConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    int hierarchyLevel,
    const java::ArrayList<RadianceHierarchyLink> *interactionsToRender,
    double epsilon)
{
    if ( renderOptions == nullptr ) {
        return;
    }

    renderNonSelectedPatchesGray(
        scene,
        renderOptions,
        primaryPatchIndex,
        secondaryPatchIndex,
        interactionsToRender);

    const RadianceHierarchyView *view = RadianceHierarchyOpenGLRenderer::hierarchyView(scene);
    const RpkElement *primaryTopLevelElement = selectedPatchRoot(scene, primaryPatchIndex);
    if ( primaryTopLevelElement != nullptr ) {
        const int maxLevel = maxLevelFromElement(primaryTopLevelElement);
        const int clampedLevel = clampLevel(hierarchyLevel, maxLevel);

        RpkConfiguration selectedRenderOptions = *renderOptions;
        selectedRenderOptions.getRendererConfiguration()->setSurfaces(true);
        selectedRenderOptions.getRendererConfiguration()->setWires(true);

        renderElementAtLevel(view, primaryTopLevelElement, clampedLevel, &selectedRenderOptions);
        drawSelectedPatchCenterMarker(view, primaryTopLevelElement, renderOptions, epsilon);
    }
}

void
GlutDebugPatchHierarchy::renderSecondarySelectedPatchMarker(
    const Scene *scene,
    const RpkConfiguration *renderOptions,
    int secondaryPatchIndex,
    int hierarchyLevel)
{
    if ( scene == nullptr || renderOptions == nullptr ) {
        return;
    }

    const RpkElement *secondaryTopLevelElement = selectedPatchRoot(scene, secondaryPatchIndex);
    drawSecondarySelectedPatchMarker(
        RadianceHierarchyOpenGLRenderer::hierarchyView(scene),
        secondaryTopLevelElement,
        renderOptions,
        hierarchyLevel);
}
