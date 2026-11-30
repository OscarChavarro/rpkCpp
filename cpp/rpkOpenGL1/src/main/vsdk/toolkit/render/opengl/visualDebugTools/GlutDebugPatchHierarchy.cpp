#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugPatchHierarchy.h"

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/galerkin/GalerkinElement.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl/GalerkinOpenGLRenderer.h"
#include "vsdk/toolkit/render/opengl/Opengl.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/tonemap/ToneMap.h"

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

const GalerkinElement *
GlutDebugPatchHierarchy::selectedPatchRoot(const Scene *scene, int patchIndex) {
    if ( scene == nullptr || scene->patchList == nullptr ) {
        return nullptr;
    }
    if ( patchIndex < 0 || patchIndex >= scene->patchList->size() ) {
        return nullptr;
    }

    const Patch *patch = scene->patchList->get(patchIndex);
    if ( patch == nullptr || GalerkinRadianceMethod::galerkinState.boundElement(patch) == nullptr ) {
        return nullptr;
    }
    if ( GalerkinRadianceMethod::galerkinState.boundElement(patch)->getClassName() != ElementTypes::ELEMENT_GALERKIN ) {
        return nullptr;
    }

    return static_cast<const GalerkinElement *>(GalerkinRadianceMethod::galerkinState.boundElement(patch));
}

int
GlutDebugPatchHierarchy::maxLevelFromElement(const GalerkinElement *element) {
    if ( element == nullptr || element->getRegularSubElements() == nullptr ) {
        return 0;
    }

    int maxDepth = 0;
    for ( int i = 0; i < 4; i++ ) {
        const GalerkinElement *child = static_cast<const GalerkinElement *>(element->getRegularSubElements()[i]);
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
    const GalerkinElement *element,
    const RendererConfiguration *renderOptions)
{
    if ( element == nullptr || renderOptions == nullptr ) {
        return;
    }
    const ToneMappingContext *toneMapOptions =
        element->getGalerkinState() == nullptr ? nullptr : element->getGalerkinState()->toneMapOptions;
    if ( toneMapOptions == nullptr ) {
        return;
    }
    if ( element->isCluster() ) {
        return;
    }

    Vector3Dd vertices[4];
    const int numberOfVertices = element->vertices(vertices);
    if ( numberOfVertices < 3 ) {
        return;
    }

    double grayValue = OUTLINE_MIN_GRAY;

    if ( renderOptions->isDrawSurfaces() ) {
        ColorRgb radianceSample{};
        if ( element->getRadiance() != nullptr ) {
            radianceSample = static_cast<ColorRgb>(element->getRadiance()[0]);
        }

        if ( element->getGalerkinState() != nullptr
             && element->getGalerkinState()->useAmbientRadiance
             && element->getPatch() != nullptr
             && GalerkinRadianceMethod::galerkinState.boundElement(element->getPatch()) != nullptr ) {
            const ColorRgb &reflectance =
                GalerkinRadianceMethod::galerkinState.boundElement(element->getPatch())->getRd();
            const ColorRgb &ambient = element->getGalerkinState()->ambientRadiance;
            radianceSample = ColorRgb(
                radianceSample.getR() + reflectance.getR() * ambient.getR(),
                radianceSample.getG() + reflectance.getG() * ambient.getG(),
                radianceSample.getB() + reflectance.getB() * ambient.getB());
        }

        const ColorRgb rgbColor = ToneMap::radianceToRgb(radianceSample, *toneMapOptions);
        grayValue = toneMappedGrayAndDarkened(toneMapOptions->getColorSpace().spectrumLuminance(rgbColor.getR(), rgbColor.getG(), rgbColor.getB()));
        glColor3d(grayValue, grayValue, grayValue);
        Opengl::openGlRenderPolygonFlat(numberOfVertices, vertices);
    }

    double outlineGray = grayValue;
    if ( renderOptions->isDrawSurfaces() ) {
        outlineGray *= OUTLINE_FROM_SURFACE_FACTOR;
    } else {
        outlineGray = toneMappedGrayAndDarkened(toneMapOptions->getColorSpace().spectrumLuminance(
            renderOptions->getOutlineColor().getR(),
            renderOptions->getOutlineColor().getG(),
            renderOptions->getOutlineColor().getB()));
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
    const RendererConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    const java::ArrayList<Interaction *> *interactionsToRender)
{
    if ( scene == nullptr || renderOptions == nullptr || scene->patchList == nullptr ) {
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
        if ( patch == nullptr || GalerkinRadianceMethod::galerkinState.boundElement(patch) == nullptr ) {
            continue;
        }
        if ( GalerkinRadianceMethod::galerkinState.boundElement(patch)->getClassName() != ElementTypes::ELEMENT_GALERKIN ) {
            continue;
        }

        if ( secondaryPatchIndex < 0 && interactionsToRender != nullptr ) {
            bool isInteractingWithPrimary = false;
            for ( int i = 0; i < interactionsToRender->size(); i++ ) {
                const Interaction *interaction = interactionsToRender->get(i);
                if ( interaction == nullptr ) {
                    continue;
                }

                const Patch *sourcePatch =
                    interaction->getSourceElement() == nullptr ? nullptr : interaction->getSourceElement()->getPatch();
                const Patch *receiverPatch =
                    interaction->getReceiverElement() == nullptr ? nullptr : interaction->getReceiverElement()->getPatch();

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

        const GalerkinElement *element = dynamic_cast<const GalerkinElement *>(GalerkinRadianceMethod::galerkinState.boundElement(patch));
        renderElementGray(element, renderOptions);
    }
}

void
GlutDebugPatchHierarchy::renderElementAtLevel(
    const GalerkinElement *element,
    int hierarchyLevel,
    const RendererConfiguration *renderOptions)
{
    if ( element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( hierarchyLevel <= 0 || element->getRegularSubElements() == nullptr ) {
        GalerkinOpenGLRenderer::drawElement(element, GalerkinElement::renderMode(renderOptions), renderOptions);
        return;
    }

    for ( int i = 0; i < 4; i++ ) {
        const GalerkinElement *child = static_cast<const GalerkinElement *>(element->getRegularSubElements()[i]);
        if ( child != nullptr ) {
            renderElementAtLevel(child, hierarchyLevel - 1, renderOptions);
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
    const RendererConfiguration *renderOptions,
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
    const GalerkinElement *topLevelElement,
    const RendererConfiguration *renderOptions,
    double epsilon)
{
    if ( topLevelElement == nullptr || renderOptions == nullptr ) {
        return;
    }

    Vector3Dd vertices[8];
    const int numberOfVertices = topLevelElement->vertices(vertices);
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
    if ( topLevelElement->getPatch() != nullptr ) {
        normal = topLevelElement->getPatch()->getNormal();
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
    const Vector3Dd center = topLevelElement->midPoint();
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
    const java::ArrayList<Interaction *> *interactionsToRender)
{
    if ( interactionsToRender == nullptr ) {
        return;
    }

    GLint previousShadeModel = GL_FLAT;
    glGetIntegerv(GL_SHADE_MODEL, &previousShadeModel);
    glShadeModel(GL_SMOOTH);

    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glLineWidth(2.0);

    for ( int i = 0; i < interactionsToRender->size(); i++ ) {
        const Interaction *interaction = interactionsToRender->get(i);
        if ( interaction == nullptr
             || interaction->getSourceElement() == nullptr
             || interaction->getReceiverElement() == nullptr ) {
            continue;
        }

        GlutDebugPatchHierarchy::drawGradientLine(
            interaction->getSourceElement()->midPoint(),
            interaction->getReceiverElement()->midPoint());
    }

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glShadeModel(previousShadeModel);
}

void
GlutDebugPatchHierarchy::renderInteractionBetweenSelected(
    const Scene *scene,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    const java::ArrayList<Interaction *> *interactionsToRender)
{
    (void)secondaryPatchIndex;
    if ( scene == nullptr ) {
        return;
    }
    if ( primaryPatchIndex < 0 ) {
        return;
    }
    drawInteractions(interactionsToRender);
}

void
GlutDebugPatchHierarchy::renderInteractingPatchesAtLevelIfNoSecondary(
    const Scene *scene,
    const RendererConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    int hierarchyLevel,
    const java::ArrayList<Interaction *> *interactionsToRender)
{
    if ( scene == nullptr || renderOptions == nullptr || interactionsToRender == nullptr ) {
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
        const Interaction *interaction = interactionsToRender->get(i);
        if ( interaction == nullptr ) {
            continue;
        }

        const Patch *sourcePatch =
            interaction->getSourceElement() == nullptr ? nullptr : interaction->getSourceElement()->getPatch();
        const Patch *receiverPatch =
            interaction->getReceiverElement() == nullptr ? nullptr : interaction->getReceiverElement()->getPatch();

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

    RendererConfiguration interactingRenderOptions = *renderOptions;
    interactingRenderOptions.setDrawSurfaces(true);
    interactingRenderOptions.setDrawOutlines(true);
    interactingRenderOptions.setOutlineColor({1.0, 1.0, 0.0});

    GLint previousDepthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glDepthFunc(GL_LEQUAL);
    glLineWidth(2.0);

    for ( int i = 0; i < interactingPatches.size(); i++ ) {
        const GalerkinElement *topLevelElement = GalerkinElement::fromPatch(&GalerkinRadianceMethod::galerkinState, interactingPatches.get(i));
        if ( topLevelElement == nullptr || topLevelElement->isCluster() ) {
            continue;
        }

        const int maxLevel = maxLevelFromElement(topLevelElement);
        const int clampedLevel = clampLevel(hierarchyLevel, maxLevel);
        renderElementAtLevel(topLevelElement, clampedLevel, &interactingRenderOptions);
    }

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glDepthFunc(previousDepthFunc);
}

void
GlutDebugPatchHierarchy::drawSecondarySelectedPatchMarker(
    const GalerkinElement *topLevelElement,
    const RendererConfiguration *renderOptions,
    int hierarchyLevel)
{
    if ( topLevelElement == nullptr || renderOptions == nullptr || topLevelElement->isCluster() ) {
        return;
    }

    const int maxLevel = maxLevelFromElement(topLevelElement);
    const int secondaryHierarchyLevel = clampLevel(hierarchyLevel, maxLevel);

    RendererConfiguration secondaryRenderOptions = *renderOptions;
    secondaryRenderOptions.setDrawSurfaces(true);
    secondaryRenderOptions.setDrawOutlines(true);
    secondaryRenderOptions.setOutlineColor({1.0, 1.0, 0.0});

    GLint previousDepthFunc = GL_LESS;
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunc);
    GLdouble previousLineWidth = 1.0;
    glGetDoublev(GL_LINE_WIDTH, &previousLineWidth);
    glDepthFunc(GL_LEQUAL);
    glLineWidth(2.0);

    renderElementAtLevel(topLevelElement, secondaryHierarchyLevel, &secondaryRenderOptions);

    glLineWidth(static_cast<GLfloat>(previousLineWidth)); // OpenGL has no double line width
    glDepthFunc(previousDepthFunc);
}

int
GlutDebugPatchHierarchy::maxLevelForSelectedPatch(const Scene *scene, int patchIndex) {
    const GalerkinElement *topLevelElement = selectedPatchRoot(scene, patchIndex);
    return maxLevelFromElement(topLevelElement);
}

int
GlutDebugPatchHierarchy::maxLevelAcrossScene(const Scene *scene) {
    if ( scene == nullptr || scene->patchList == nullptr ) {
        return 0;
    }

    int maxLevel = 0;
    for ( int patchIndex = 0; patchIndex < scene->patchList->size(); patchIndex++ ) {
        const GalerkinElement *topLevelElement = selectedPatchRoot(scene, patchIndex);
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
    const RendererConfiguration *renderOptions,
    int primaryPatchIndex,
    int secondaryPatchIndex,
    int hierarchyLevel,
    const java::ArrayList<Interaction *> *interactionsToRender,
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

    const GalerkinElement *primaryTopLevelElement = selectedPatchRoot(scene, primaryPatchIndex);
    if ( primaryTopLevelElement != nullptr ) {
        const int maxLevel = maxLevelFromElement(primaryTopLevelElement);
        const int clampedLevel = clampLevel(hierarchyLevel, maxLevel);

        RendererConfiguration selectedRenderOptions = *renderOptions;
        selectedRenderOptions.setDrawSurfaces(true);
        selectedRenderOptions.setDrawOutlines(true);

        renderElementAtLevel(primaryTopLevelElement, clampedLevel, &selectedRenderOptions);
        drawSelectedPatchCenterMarker(primaryTopLevelElement, renderOptions, epsilon);
    }
}

void
GlutDebugPatchHierarchy::renderSecondarySelectedPatchMarker(
    const Scene *scene,
    const RendererConfiguration *renderOptions,
    int secondaryPatchIndex,
    int hierarchyLevel)
{
    if ( scene == nullptr || renderOptions == nullptr ) {
        return;
    }

    const GalerkinElement *secondaryTopLevelElement = selectedPatchRoot(scene, secondaryPatchIndex);
    drawSecondarySelectedPatchMarker(secondaryTopLevelElement, renderOptions, hierarchyLevel);
}
