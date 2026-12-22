#include "vsdk/toolkit/render/opengl/RadianceHierarchyOpenGLRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#include "vsdk/toolkit/render/opengl/Opengl.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"

const RadianceHierarchyView *
RadianceHierarchyOpenGLRenderer::hierarchyView(const RadianceElementTable *radianceElements) {
    return radianceElements == nullptr ? nullptr : radianceElements->getHierarchyView();
}

const RadianceHierarchyView *
RadianceHierarchyOpenGLRenderer::hierarchyView(const Scene *scene) {
    return scene == nullptr ? nullptr : RadianceHierarchyOpenGLRenderer::hierarchyView(scene->getRadianceElements());
}

const RpkElement *
RadianceHierarchyOpenGLRenderer::topLevelElement(const RadianceElementTable *radianceElements, const Patch *patch) {
    if ( patch == nullptr || RadianceHierarchyOpenGLRenderer::hierarchyView(radianceElements) == nullptr ) {
        return nullptr;
    }
    return radianceElements->get(patch->getFaceIndex());
}

const RpkElement *
RadianceHierarchyOpenGLRenderer::topLevelElement(const Scene *scene, const Patch *patch) {
    return scene == nullptr ? nullptr : RadianceHierarchyOpenGLRenderer::topLevelElement(scene->getRadianceElements(), patch);
}

int
RadianceHierarchyOpenGLRenderer::renderMode(const RpkConfiguration *renderOptions) {
    if ( renderOptions == nullptr ) {
        return FLAT_MODE;
    }

    int renderCode = 0;
    if ( renderOptions->getRendererConfiguration()->isWiresSet() ) {
        renderCode |= OUTLINE_MODE;
    }
    if ( renderOptions->isSmoothShading() ) {
        renderCode |= GOURAUD_MODE;
    } else {
        renderCode |= FLAT_MODE;
    }
    return renderCode;
}

void
RadianceHierarchyOpenGLRenderer::renderPatch(
    const Patch *patch,
    const RpkConfiguration *renderOptions,
    const RadianceElementTable *radianceElements)
{
    if ( patch == nullptr ) {
        return;
    }
    RadianceHierarchyOpenGLRenderer::renderElementHierarchy(
        RadianceHierarchyOpenGLRenderer::hierarchyView(radianceElements),
        RadianceHierarchyOpenGLRenderer::topLevelElement(radianceElements, patch),
        renderOptions);
}

void
RadianceHierarchyOpenGLRenderer::renderElementHierarchy(
    const RadianceHierarchyView *view,
    const RpkElement *element,
    const RpkConfiguration *renderOptions)
{
    if ( view == nullptr || element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( element->getRegularSubElements() == nullptr ) {
        RadianceHierarchyOpenGLRenderer::drawElement(view, element, RadianceHierarchyOpenGLRenderer::renderMode(renderOptions), renderOptions);
    } else {
        for ( int i = 0; i < 4; i++ ) {
            RadianceHierarchyOpenGLRenderer::renderElementHierarchy(view, element->getRegularSubElements()[i], renderOptions);
        }
    }
}

void
RadianceHierarchyOpenGLRenderer::drawElement(
    const RadianceHierarchyView *view,
    const RpkElement *element,
    int mode,
    const RpkConfiguration *renderOptions)
{
    if ( view == nullptr || element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( element->isCluster() ) {
        if ( mode & OUTLINE_MODE ) {
            RenderOpenGL::renderBoundingBox(view->getClusterBounds(element));
        }
        return;
    }

    Vector3Dd p[8];
    int numberOfVertices = view->getVertices(element, p);

    // Draw surfaces
    if ( renderOptions->getRendererConfiguration()->isSurfacesSet() ) {
        const ToneMappingContext *toneMapOptions = view->getToneMapping();
        if ( toneMapOptions == nullptr ) {
            return;
        }

        if ( mode & FLAT_MODE ) {
            const ColorRgb color = ToneMap::radianceToRgb(view->getDisplayRadiance(element), *toneMapOptions);
            Opengl::openGlRenderSetColor(&color, renderOptions);
            Opengl::openGlRenderPolygonFlat(numberOfVertices, p);
        } else if ( mode & GOURAUD_MODE ) {
            ColorRgb vertRadiosity[4];

            if ( numberOfVertices == 3 ) {
                vertRadiosity[0] = view->getDisplayRadianceAt(element, 0.0, 0.0);
                vertRadiosity[1] = view->getDisplayRadianceAt(element, 1.0, 0.0);
                vertRadiosity[2] = view->getDisplayRadianceAt(element, 0.0, 1.0);
            } else {
                vertRadiosity[0] = view->getDisplayRadianceAt(element, 0.0, 0.0);
                vertRadiosity[1] = view->getDisplayRadianceAt(element, 1.0, 0.0);
                vertRadiosity[2] = view->getDisplayRadianceAt(element, 1.0, 1.0);
                vertRadiosity[3] = view->getDisplayRadianceAt(element, 0.0, 1.0);
            }

            ColorRgb vertexColors[4];
            for ( int i = 0; i < numberOfVertices; i++ ) {
                vertexColors[i] = ToneMap::radianceToRgb(vertRadiosity[i], *toneMapOptions);
            }

            Opengl::openGlRenderPolygonGouraud(numberOfVertices, p, vertexColors, renderOptions);
        }
    }

    // Draw outlines
    if ( mode & OUTLINE_MODE ) {
        const ColorRgb &outlineColor = renderOptions->getRendererConfiguration()->getWireColor();
        Opengl::openGlRenderSetColor(&outlineColor, renderOptions);
        if ( numberOfVertices == 3 ) {
            Opengl::openGlRenderSetColor(&outlineColor, renderOptions);
            Opengl::openGlRenderLine(&p[0], &p[1]);
            Opengl::openGlRenderLine(&p[1], &p[2]);
            Opengl::openGlRenderLine(&p[2], &p[0]);
        } else {
            const ColorRgb green(0.0, 1.0, 0.0);

            Opengl::openGlRenderSetColor(&green, renderOptions);
            Opengl::openGlRenderLine(&p[0], &p[1]);
            Opengl::openGlRenderLine(&p[1], &p[2]);
            Opengl::openGlRenderLine(&p[2], &p[3]);
            Opengl::openGlRenderLine(&p[3], &p[0]);
        }
    }
}

void
RadianceHierarchyOpenGLRenderer::renderScene(
    const Scene *scene,
    const RpkConfiguration *renderOptions,
    const GlutDebugState *debugState)
{
    if ( scene == nullptr || renderOptions == nullptr ) {
        return;
    }

    const RadianceElementTable *radianceElements = scene->getRadianceElements();

    if ( debugState == nullptr ) {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            RadianceHierarchyOpenGLRenderer::renderPatch(scene->patchList->get(i), renderOptions, radianceElements);
        }
        return;
    }

    RpkConfiguration modifiedRenderOptions = *renderOptions;
    for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
        if ( debugState->showSelectedPathOnly ) {
            if ( i == debugState->primarySelectedPatch ) {
                modifiedRenderOptions.getRendererConfiguration()->setWires(true);
                modifiedRenderOptions.getRendererConfiguration()->setWireColor({1.0, 0.0, 0.0});
            } else {
                modifiedRenderOptions.getRendererConfiguration()->setWires(false);
            }
            RadianceHierarchyOpenGLRenderer::renderPatch(scene->patchList->get(i), &modifiedRenderOptions, radianceElements);
        } else {
            modifiedRenderOptions.getRendererConfiguration()->setWireColor({0.4, 0.1, 0.1});
            if ( i == debugState->primarySelectedPatch ) {
                modifiedRenderOptions.getRendererConfiguration()->setWireColor({0.0, 0.0, 1.0});
            }
            RadianceHierarchyOpenGLRenderer::renderPatch(scene->patchList->get(i), &modifiedRenderOptions, radianceElements);
        }
    }
}
