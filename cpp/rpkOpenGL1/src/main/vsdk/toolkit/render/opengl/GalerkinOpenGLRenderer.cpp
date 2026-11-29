#include "vsdk/toolkit/galerkin/GalerkinRadianceMethod.h"
#include "vsdk/toolkit/render/opengl/GalerkinOpenGLRenderer.h"

#include "vsdk/toolkit/galerkin/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/GalerkinElement.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#include "vsdk/toolkit/render/opengl/Opengl.h"
#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#include "vsdk/toolkit/tonemap/ToneMap.h"

void
GalerkinOpenGLRenderer::galerkinRenderPatch(
    const Patch *patch,
    const Camera * /*camera*/,
    const RendererConfiguration *renderOptions)
{
    if ( patch == nullptr ) {
        return;
    }
    GalerkinOpenGLRenderer::renderElementHierarchy(GalerkinElement::fromPatch(&GalerkinRadianceMethod::galerkinState, patch), renderOptions);
}

void
GalerkinOpenGLRenderer::renderElementHierarchy(const GalerkinElement *element, const RendererConfiguration *renderOptions) {
    if ( element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( element->getRegularSubElements() == nullptr ) {
        GalerkinOpenGLRenderer::drawElement(element, GalerkinElement::renderMode(renderOptions), renderOptions);
    } else {
        for ( int i = 0; i < 4; i++ ) {
            const GalerkinElement *child = static_cast<const GalerkinElement *>(element->getRegularSubElements()[i]);
            GalerkinOpenGLRenderer::renderElementHierarchy(child, renderOptions);
        }
    }
}

void
GalerkinOpenGLRenderer::drawElement(const GalerkinElement *element, int mode, const RendererConfiguration *renderOptions) {
    if ( element == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( element->isCluster() ) {
        if ( mode & GalerkinElementRenderMode::OUTLINE ) {
            RenderOpenGL::renderBoundingBox(element->getGeometry()->getBoundingBox());
        }
        return;
    }

    Vector3Dd p[4];
    int numberOfVertices = element->vertices(p);

    // Draw surfaces
    if ( renderOptions->isDrawSurfaces() ) {
        const ToneMappingContext *toneMapOptions =
            element->getGalerkinState() == nullptr ? nullptr : element->getGalerkinState()->toneMapOptions;
        if ( toneMapOptions == nullptr ) {
            return;
        }

        if ( mode & GalerkinElementRenderMode::FLAT ) {
            ColorRgb color{};
            const ColorRgb &rho = element->getGalerkinState()->topLevelElement(element->getPatch())->getRd();

            if ( element->getGalerkinState()->useAmbientRadiance ) {
                const ColorRgb &ambient = element->getGalerkinState()->ambientRadiance;
                const ColorRgb radiance = static_cast<ColorRgb>(element->getRadiance()[0]);
                const ColorRgb radVis(rho.getR() * ambient.getR() + radiance.getR(),
                                      rho.getG() * ambient.getG() + radiance.getG(),
                                      rho.getB() * ambient.getB() + radiance.getB());
                color = ToneMap::radianceToRgb(radVis, *toneMapOptions);
            } else {
                color = ToneMap::radianceToRgb(static_cast<ColorRgb>(element->getRadiance()[0]), *toneMapOptions);
            }
            Opengl::openGlRenderSetColor(&color, renderOptions);
            Opengl::openGlRenderPolygonFlat(numberOfVertices, p);
        } else if ( mode & GalerkinElementRenderMode::GOURAUD ) {
            ColorRgb vertRadiosity[4];

            if ( numberOfVertices == 3 ) {
                vertRadiosity[0] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 0.0, 0.0);
                vertRadiosity[1] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 1.0, 0.0);
                vertRadiosity[2] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 0.0, 1.0);
            } else {
                vertRadiosity[0] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 0.0, 0.0);
                vertRadiosity[1] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 1.0, 0.0);
                vertRadiosity[2] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 1.0, 1.0);
                vertRadiosity[3] = GalerkinBasis::radianceAtPoint(element, element->getRadiance(), 0.0, 1.0);
            }

            if ( element->getGalerkinState()->useAmbientRadiance ) {
                const ColorRgb &reflectivity = element->getGalerkinState()->topLevelElement(element->getPatch())->getRd();
                const ColorRgb &ambientRadiance = element->getGalerkinState()->ambientRadiance;
                const ColorRgb ambient(reflectivity.getR() * ambientRadiance.getR(),
                                       reflectivity.getG() * ambientRadiance.getG(),
                                       reflectivity.getB() * ambientRadiance.getB());
                for ( int i = 0; i < numberOfVertices; i++ ) {
                    vertRadiosity[i] = vertRadiosity[i].add(ambient);
                }
            }

            ColorRgb vertexColors[4];
            for ( int i = 0; i < numberOfVertices; i++ ) {
                vertexColors[i] = ToneMap::radianceToRgb(vertRadiosity[i], *toneMapOptions);
            }

            Opengl::openGlRenderPolygonGouraud(numberOfVertices, p, vertexColors, renderOptions);
        }
    }

    // Draw outlines
    if ( mode & GalerkinElementRenderMode::OUTLINE ) {
        const ColorRgb &outlineColor = renderOptions->getOutlineColor();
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
GalerkinOpenGLRenderer::renderScene(
    const Scene *scene,
    const RendererConfiguration *renderOptions,
    const GlutDebugState *debugState)
{
    if ( scene == nullptr || renderOptions == nullptr ) {
        return;
    }

    if ( renderOptions->isFrustumCulling() ) {
        Opengl::openGlRenderWorldOctree(scene, GalerkinOpenGLRenderer::galerkinRenderPatch, renderOptions);
        return;
    }

    if ( debugState == nullptr ) {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            GalerkinOpenGLRenderer::galerkinRenderPatch(scene->patchList->get(i), scene->camera, renderOptions);
        }
        return;
    }

    RendererConfiguration modifiedRenderOptions = *renderOptions;
    for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
        if ( debugState->showSelectedPathOnly ) {
            if ( i == debugState->primarySelectedPatch ) {
                modifiedRenderOptions.setDrawOutlines(true);
                modifiedRenderOptions.setOutlineColor({1.0, 0.0, 0.0});
            } else {
                modifiedRenderOptions.setDrawOutlines(false);
            }
            GalerkinOpenGLRenderer::galerkinRenderPatch(scene->patchList->get(i), scene->camera, &modifiedRenderOptions);
        } else {
            modifiedRenderOptions.setOutlineColor({0.4, 0.1, 0.1});
            if ( i == debugState->primarySelectedPatch ) {
                modifiedRenderOptions.setOutlineColor({0.0, 0.0, 1.0});
            }
            GalerkinOpenGLRenderer::galerkinRenderPatch(scene->patchList->get(i), scene->camera, &modifiedRenderOptions);
        }
    }
}
