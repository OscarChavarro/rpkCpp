package vsdk.toolkit.render.jogl;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.options.RpkConfiguration;
import vsdk.toolkit.render.jogl.visualDebugTools.GlutDebugState;
import vsdk.toolkit.scene.RadianceElementTable;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

/**
Renders the element hierarchies of the radiance method bound to a scene,
through the RadianceHierarchyView the method publishes in the scene's
RadianceElementTable: the leaf elements of every face, flat or Gouraud
shaded with the radiance the method displays, and their outlines
*/
public final class RadianceHierarchyOpenGLRenderer {
    // Element render modes, additive
    private static final int OUTLINE_MODE = 0x01;
    private static final int FLAT_MODE = 0x02;
    private static final int GOURAUD_MODE = 0x04;

    private RadianceHierarchyOpenGLRenderer() {
    }

    /** The hierarchy view bound to the scene, or null when its radiance method gives none */
    public static RadianceHierarchyView hierarchyView(Scene scene) {
        return scene == null ? null : RadianceHierarchyOpenGLRenderer.hierarchyView(scene.getRadianceElements());
    }

    public static RadianceHierarchyView hierarchyView(RadianceElementTable radianceElements) {
        return radianceElements == null ? null : radianceElements.getHierarchyView();
    }

    /** Top-level element of the patch in the hierarchy bound to the scene, or null */
    public static RpkElement topLevelElement(Scene scene, Patch patch) {
        return scene == null ? null : RadianceHierarchyOpenGLRenderer.topLevelElement(scene.getRadianceElements(), patch);
    }

    public static RpkElement topLevelElement(RadianceElementTable radianceElements, Patch patch) {
        if ( patch == null || RadianceHierarchyOpenGLRenderer.hierarchyView(radianceElements) == null ) {
            return null;
        }
        return radianceElements.get(patch.getFaceIndex());
    }

    public static int renderMode(RpkConfiguration renderOptions) {
        if ( renderOptions == null ) {
            return FLAT_MODE;
        }

        int renderCode = 0;
        if ( renderOptions.getRendererConfiguration().isWiresSet() ) {
            renderCode |= OUTLINE_MODE;
        }
        if ( renderOptions.isSmoothShading() ) {
            renderCode |= GOURAUD_MODE;
        }
        else {
            renderCode |= FLAT_MODE;
        }
        return renderCode;
    }

    private static void renderPatch(
        Patch patch,
        RpkConfiguration renderOptions,
        RadianceElementTable radianceElements)
    {
        if ( patch == null ) {
            return;
        }
        RadianceHierarchyOpenGLRenderer.renderElementHierarchy(
            RadianceHierarchyOpenGLRenderer.hierarchyView(radianceElements),
            RadianceHierarchyOpenGLRenderer.topLevelElement(radianceElements, patch),
            renderOptions);
    }

    public static void renderElementHierarchy(
        RadianceHierarchyView view,
        RpkElement element,
        RpkConfiguration renderOptions)
    {
        if ( view == null || element == null || renderOptions == null ) {
            return;
        }

        if ( element.getRegularSubElements() == null ) {
            RadianceHierarchyOpenGLRenderer.drawElement(view, element, RadianceHierarchyOpenGLRenderer.renderMode(renderOptions), renderOptions);
        }
        else {
            for ( int i = 0; i < 4; i++ ) {
                RadianceHierarchyOpenGLRenderer.renderElementHierarchy(view, element.getRegularSubElements()[i], renderOptions);
            }
        }
    }

    public static void drawElement(
        RadianceHierarchyView view,
        RpkElement element,
        int mode,
        RpkConfiguration renderOptions)
    {
        if ( view == null || element == null || renderOptions == null ) {
            return;
        }

        if ( element.isCluster() ) {
            if ( (mode & OUTLINE_MODE) != 0 ) {
                RenderOpenGL.renderBoundingBox(view.getClusterBounds(element));
            }
            return;
        }

        Vector3Dd[] p = new Vector3Dd[8];
        int numberOfVertices = view.getVertices(element, p);

        // Draw surfaces
        if ( renderOptions.getRendererConfiguration().isSurfacesSet() ) {
            ToneMappingContext toneMapOptions = view.getToneMapping();
            if ( toneMapOptions == null ) {
                return;
            }

            if ( (mode & FLAT_MODE) != 0 ) {
                ColorRgb color = ToneMap.radianceToRgb(view.getDisplayRadiance(element), toneMapOptions);
                Opengl.openGlRenderSetColor(color, renderOptions);
                Opengl.openGlRenderPolygonFlat(numberOfVertices, p);
            }
            else if ( (mode & GOURAUD_MODE) != 0 ) {
                ColorRgb[] vertRadiosity = new ColorRgb[4];

                if ( numberOfVertices == 3 ) {
                    vertRadiosity[0] = view.getDisplayRadianceAt(element, 0.0, 0.0);
                    vertRadiosity[1] = view.getDisplayRadianceAt(element, 1.0, 0.0);
                    vertRadiosity[2] = view.getDisplayRadianceAt(element, 0.0, 1.0);
                }
                else {
                    vertRadiosity[0] = view.getDisplayRadianceAt(element, 0.0, 0.0);
                    vertRadiosity[1] = view.getDisplayRadianceAt(element, 1.0, 0.0);
                    vertRadiosity[2] = view.getDisplayRadianceAt(element, 1.0, 1.0);
                    vertRadiosity[3] = view.getDisplayRadianceAt(element, 0.0, 1.0);
                }

                ColorRgb[] vertexColors = new ColorRgb[4];
                for ( int i = 0; i < numberOfVertices; i++ ) {
                    vertexColors[i] = ToneMap.radianceToRgb(vertRadiosity[i], toneMapOptions);
                }

                Opengl.openGlRenderPolygonGouraud(numberOfVertices, p, vertexColors, renderOptions);
            }
        }

        // Draw outlines
        if ( (mode & OUTLINE_MODE) != 0 ) {
            ColorRgb outlineColor = renderOptions.getRendererConfiguration().getWireColor();
            Opengl.openGlRenderSetColor(outlineColor, renderOptions);
            if ( numberOfVertices == 3 ) {
                Opengl.openGlRenderSetColor(outlineColor, renderOptions);
                Opengl.openGlRenderLine(p[0], p[1]);
                Opengl.openGlRenderLine(p[1], p[2]);
                Opengl.openGlRenderLine(p[2], p[0]);
            }
            else {
                ColorRgb green = new ColorRgb(0.0, 1.0, 0.0);

                Opengl.openGlRenderSetColor(green, renderOptions);
                Opengl.openGlRenderLine(p[0], p[1]);
                Opengl.openGlRenderLine(p[1], p[2]);
                Opengl.openGlRenderLine(p[2], p[3]);
                Opengl.openGlRenderLine(p[3], p[0]);
            }
        }
    }

    public static void renderScene(
        Scene scene,
        RpkConfiguration renderOptions,
        GlutDebugState debugState)
    {
        if ( scene == null || renderOptions == null ) {
            return;
        }

        RadianceElementTable radianceElements = scene.getRadianceElements();

        if ( debugState == null ) {
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                RadianceHierarchyOpenGLRenderer.renderPatch(scene.patchList.get(i), renderOptions, radianceElements);
            }
            return;
        }

        RpkConfiguration modifiedRenderOptions = new RpkConfiguration(renderOptions);
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            if ( debugState.showSelectedPathOnly ) {
                if ( i == debugState.primarySelectedPatch ) {
                    modifiedRenderOptions.getRendererConfiguration().setWires(true);
                    modifiedRenderOptions.getRendererConfiguration().setWireColor(new ColorRgb(1.0, 0.0, 0.0));
                }
                else {
                    modifiedRenderOptions.getRendererConfiguration().setWires(false);
                }
                RadianceHierarchyOpenGLRenderer.renderPatch(scene.patchList.get(i), modifiedRenderOptions, radianceElements);
            }
            else {
                modifiedRenderOptions.getRendererConfiguration().setWireColor(new ColorRgb(0.4, 0.1, 0.1));
                if ( i == debugState.primarySelectedPatch ) {
                    modifiedRenderOptions.getRendererConfiguration().setWireColor(new ColorRgb(0.0, 0.0, 1.0));
                }
                RadianceHierarchyOpenGLRenderer.renderPatch(scene.patchList.get(i), modifiedRenderOptions, radianceElements);
            }
        }
    }
}
