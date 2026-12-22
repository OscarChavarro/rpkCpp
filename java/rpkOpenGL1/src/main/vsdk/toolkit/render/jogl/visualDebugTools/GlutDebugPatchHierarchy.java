package vsdk.toolkit.render.jogl.visualDebugTools;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.options.RpkConfiguration;
import vsdk.toolkit.render.jogl.Opengl;
import vsdk.toolkit.render.jogl.RadianceHierarchyOpenGLRenderer;
import vsdk.toolkit.scene.RadianceHierarchyLink;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

public final class GlutDebugPatchHierarchy {
    private static final double GRAY_DARKEN_FACTOR = 0.42;
    private static final double GRAY_CONTRAST_GAMMA = 1.20;
    private static final double OUTLINE_MIN_GRAY = 0.05;
    private static final double OUTLINE_FROM_SURFACE_FACTOR = 0.65;

    private GlutDebugPatchHierarchy() {
    }

    private static double clamp01(double value) {
        if ( value < 0.0 ) {
            return 0.0;
        }
        if ( value > 1.0 ) {
            return 1.0;
        }
        return value;
    }

    private static void addPatchIfNotPresent(
        ArrayList<Patch> patches,
        Patch patch)
    {
        if ( patches == null || patch == null ) {
            return;
        }

        for ( int i = 0; i < patches.size(); i++ ) {
            if ( patches.get(i) == patch ) {
                return;
            }
        }
        patches.add(patch);
    }

    private static double toneMappedGrayAndDarkened(double value01) {
        double adjusted = GlutDebugPatchHierarchy.clamp01(value01);
        adjusted = (double)Math.pow(adjusted, GlutDebugPatchHierarchy.GRAY_CONTRAST_GAMMA);
        adjusted *= GlutDebugPatchHierarchy.GRAY_DARKEN_FACTOR;
        return GlutDebugPatchHierarchy.clamp01(adjusted);
    }

    private static int clampLevel(int level, int maxLevel) {
        if ( level < 0 ) {
            return 0;
        }
        return level > maxLevel ? maxLevel : level;
    }

    private static RpkElement selectedPatchRoot(Scene scene, int patchIndex) {
        if ( scene == null || scene.patchList == null ) {
            return null;
        }
        if ( patchIndex < 0 || patchIndex >= scene.patchList.size() ) {
            return null;
        }

        return RadianceHierarchyOpenGLRenderer.topLevelElement(scene, scene.patchList.get(patchIndex));
    }

    public static int maxLevelFromElement(RpkElement element) {
        if ( element == null || element.getRegularSubElements() == null ) {
            return 0;
        }

        int maxDepth = 0;
        for ( int i = 0; i < 4; i++ ) {
            RpkElement child = element.getRegularSubElements()[i];
            if ( child == null ) {
                continue;
            }
            final int childDepth = 1 + maxLevelFromElement(child);
            if ( childDepth > maxDepth ) {
                maxDepth = childDepth;
            }
        }
        return maxDepth;
    }

    private static void renderElementGray(
        RadianceHierarchyView view,
        RpkElement element,
        RpkConfiguration renderOptions)
    {
        if ( view == null || element == null || renderOptions == null ) {
            return;
        }
        ToneMappingContext toneMapOptions = view.getToneMapping();
        if ( toneMapOptions == null ) {
            return;
        }
        if ( element.isCluster() ) {
            return;
        }
        GL2 gl = Opengl.getCurrentGl();
        if ( gl == null ) {
            return;
        }

        Vector3Dd[] vertices = new Vector3Dd[8];
        final int numberOfVertices = view.getVertices(element, vertices);
        if ( numberOfVertices < 3 ) {
            return;
        }

        double grayValue = OUTLINE_MIN_GRAY;

        if ( renderOptions.getRendererConfiguration().isSurfacesSet() ) {
            final ColorRgb radianceSample = view.getDisplayRadiance(element);

            final ColorRgb rgbColor = ToneMap.radianceToRgb(radianceSample, toneMapOptions);
            grayValue = toneMappedGrayAndDarkened(toneMapOptions.getColorSpace().spectrumLuminance(rgbColor.getR(), rgbColor.getG(), rgbColor.getB()));
            gl.glColor3d(grayValue, grayValue, grayValue);
            Opengl.openGlRenderPolygonFlat(numberOfVertices, vertices);
        }

        double outlineGray = grayValue;
        if ( renderOptions.getRendererConfiguration().isSurfacesSet() ) {
            outlineGray *= OUTLINE_FROM_SURFACE_FACTOR;
        }
        else {
            outlineGray = toneMappedGrayAndDarkened(toneMapOptions.getColorSpace().spectrumLuminance(
                renderOptions.getRendererConfiguration().getWireColor().getR(),
                renderOptions.getRendererConfiguration().getWireColor().getG(),
                renderOptions.getRendererConfiguration().getWireColor().getB()));
        }
        outlineGray = clamp01(outlineGray);
        if ( outlineGray < OUTLINE_MIN_GRAY ) {
            outlineGray = OUTLINE_MIN_GRAY;
        }

        gl.glColor3d(outlineGray, outlineGray, outlineGray);
        for ( int i = 0; i < numberOfVertices; i++ ) {
            final int nextIndex = (i + 1) % numberOfVertices;
            Opengl.openGlRenderLine(vertices[i], vertices[nextIndex]);
        }
    }

    private static void renderNonSelectedPatchesGray(
        Scene scene,
        RpkConfiguration renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        ArrayList<RadianceHierarchyLink> interactionsToRender)
    {
        RadianceHierarchyView view = RadianceHierarchyOpenGLRenderer.hierarchyView(scene);
        if ( view == null || renderOptions == null || scene.patchList == null ) {
            return;
        }

        Patch primaryPatch = null;
        if ( primaryPatchIndex >= 0 && primaryPatchIndex < scene.patchList.size() ) {
            primaryPatch = scene.patchList.get(primaryPatchIndex);
        }

        for ( int patchIndex = 0; patchIndex < scene.patchList.size(); patchIndex++ ) {
            if ( patchIndex == primaryPatchIndex || patchIndex == secondaryPatchIndex ) {
                continue;
            }

            Patch patch = scene.patchList.get(patchIndex);
            RpkElement element = RadianceHierarchyOpenGLRenderer.topLevelElement(scene, patch);
            if ( element == null ) {
                continue;
            }

            if ( secondaryPatchIndex < 0 && interactionsToRender != null ) {
                boolean isInteractingWithPrimary = false;
                for ( int i = 0; i < interactionsToRender.size(); i++ ) {
                    final RadianceHierarchyLink interaction = interactionsToRender.get(i);
                    final Patch sourcePatch =
                        interaction.getSource() == null ? null : view.getPatch(interaction.getSource());
                    final Patch receiverPatch =
                        interaction.getReceiver() == null ? null : view.getPatch(interaction.getReceiver());

                    final boolean isPrimaryInteraction =
                        sourcePatch == primaryPatch || receiverPatch == primaryPatch;
                    final boolean isCurrentPatchInteraction =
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

    private static void renderElementAtLevel(
        RadianceHierarchyView view,
        RpkElement element,
        int hierarchyLevel,
        RpkConfiguration renderOptions)
    {
        if ( view == null || element == null || renderOptions == null ) {
            return;
        }

        if ( hierarchyLevel <= 0 || element.getRegularSubElements() == null ) {
            RadianceHierarchyOpenGLRenderer.drawElement(view, element, RadianceHierarchyOpenGLRenderer.renderMode(renderOptions), renderOptions);
            return;
        }

        for ( int i = 0; i < 4; i++ ) {
            RpkElement child = element.getRegularSubElements()[i];
            if ( child != null ) {
                renderElementAtLevel(view, child, hierarchyLevel - 1, renderOptions);
            }
        }
    }

    private static void drawCenterMark(
        Vector3Dd center,
        double radius,
        int sides,
        Vector3Dd axisU,
        Vector3Dd axisV,
        RpkConfiguration renderOptions,
        double epsilon)
    {
        if ( renderOptions == null || sides < 3 || radius < epsilon ) {
            return;
        }

        final ColorRgb yellow = new ColorRgb(1.0, 1.0, 0.0);
        Opengl.openGlRenderSetColor(yellow, renderOptions);

        final double TWO_PI = 6.28318530717958647692;
        Vector3Dd firstVertex = new Vector3Dd();
        Vector3Dd previousVertex = new Vector3Dd();
        for ( int i = 0; i < sides; i++ ) {
            final double angle = TWO_PI * (double)i / (double)sides;
            final double u = radius * Math.cos(angle);
            final double v = radius * Math.sin(angle);

            Vector3Dd currentVertex = center.add(axisU.multiply(u)).add(axisV.multiply(v));

            if ( i == 0 ) {
                firstVertex = currentVertex;
            }
            else {
                Opengl.openGlRenderLine(previousVertex, currentVertex);
            }
            previousVertex = currentVertex;
        }
        Opengl.openGlRenderLine(previousVertex, firstVertex);
    }

    private static void drawSelectedPatchCenterMarker(
        RadianceHierarchyView view,
        RpkElement topLevelElement,
        RpkConfiguration renderOptions,
        double epsilon)
    {
        if ( view == null || topLevelElement == null || renderOptions == null ) {
            return;
        }

        Vector3Dd[] vertices = new Vector3Dd[8];
        final int numberOfVertices = view.getVertices(topLevelElement, vertices);
        if ( numberOfVertices < 3 ) {
            return;
        }

        Vector3Dd axisU = vertices[1].subtract(vertices[0]);
        if ( axisU.lengthSquared() < epsilon ) {
            axisU = vertices[2].subtract(vertices[0]);
        }
        if ( axisU.lengthSquared() < epsilon ) {
            axisU = new Vector3Dd(1.0, 0.0, 0.0);
        }
        else {
            axisU = axisU.normalized(epsilon);
        }

        Vector3Dd normal;
        final Patch patch = view.getPatch(topLevelElement);
        if ( patch != null ) {
            normal = patch.getNormal();
        }
        else {
            Vector3Dd edgeA = vertices[1].subtract(vertices[0]);
            Vector3Dd edgeB = vertices[2].subtract(vertices[0]);
            normal = edgeA.crossProduct(edgeB);
        }
        if ( normal.lengthSquared() < epsilon ) {
            normal = new Vector3Dd(0.0, 0.0, 1.0);
        }
        else {
            normal = normal.normalized(epsilon);
        }

        Vector3Dd axisV = normal.crossProduct(axisU);
        if ( axisV.lengthSquared() < epsilon ) {
            axisV = new Vector3Dd(0.0, 1.0, 0.0);
        }
        else {
            axisV = axisV.normalized(epsilon);
        }

        double averageEdgeSize = 0.0;
        for ( int i = 0; i < numberOfVertices; i++ ) {
            final int nextIndex = (i + 1) % numberOfVertices;
            averageEdgeSize += vertices[i].distance(vertices[nextIndex]);
        }
        averageEdgeSize /= (double)numberOfVertices;
        if ( averageEdgeSize < epsilon ) {
            averageEdgeSize = 0.1;
        }

        final double radius = 0.08 * averageEdgeSize;
        final Vector3Dd center = view.getMidPoint(topLevelElement);
        drawCenterMark(center, radius, 8, axisU, axisV, renderOptions, epsilon);
    }

    private static void drawGradientLine(
        Vector3Dd start,
        Vector3Dd end)
    {
        GL2 gl = Opengl.getCurrentGl();
        if ( gl == null ) {
            return;
        }
        gl.glBegin(GL.GL_LINES);
        gl.glColor3d(0.5, 0.5, 0.5);
        gl.glVertex3d(start.x(), start.y(), start.z());
        gl.glColor3d(1.0, 1.0, 1.0);
        gl.glVertex3d(end.x(), end.y(), end.z());
        gl.glEnd();
    }

    private static void drawInteractions(
        RadianceHierarchyView view,
        ArrayList<RadianceHierarchyLink> interactionsToRender)
    {
        if ( view == null || interactionsToRender == null ) {
            return;
        }
        GL2 gl = Opengl.getCurrentGl();
        if ( gl == null ) {
            return;
        }

        int[] previousShadeModel = {GL2.GL_FLAT};
        gl.glGetIntegerv(GL2.GL_SHADE_MODEL, previousShadeModel, 0);
        gl.glShadeModel(GL2.GL_SMOOTH);

        double[] previousLineWidth = {1.0};
        gl.glGetDoublev(GL.GL_LINE_WIDTH, previousLineWidth, 0);
        gl.glLineWidth(2.0f);

        for ( int i = 0; i < interactionsToRender.size(); i++ ) {
            final RadianceHierarchyLink interaction = interactionsToRender.get(i);
            if ( interaction.isEmpty() ) {
                continue;
            }

            GlutDebugPatchHierarchy.drawGradientLine(
                view.getMidPoint(interaction.getSource()),
                view.getMidPoint(interaction.getReceiver()));
        }

        gl.glLineWidth((float)previousLineWidth[0]); // OpenGL has no double line width
        gl.glShadeModel(previousShadeModel[0]);
    }

    public static void renderInteractionBetweenSelected(
        Scene scene,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        ArrayList<RadianceHierarchyLink> interactionsToRender)
    {
        if ( scene == null ) {
            return;
        }
        if ( primaryPatchIndex < 0 ) {
            return;
        }
        drawInteractions(RadianceHierarchyOpenGLRenderer.hierarchyView(scene), interactionsToRender);
    }

    public static void renderInteractingPatchesAtLevelIfNoSecondary(
        Scene scene,
        RpkConfiguration renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        int hierarchyLevel,
        ArrayList<RadianceHierarchyLink> interactionsToRender)
    {
        RadianceHierarchyView view = RadianceHierarchyOpenGLRenderer.hierarchyView(scene);
        if ( view == null || renderOptions == null || interactionsToRender == null ) {
            return;
        }
        if ( scene.patchList == null || primaryPatchIndex < 0 || primaryPatchIndex >= scene.patchList.size() ) {
            return;
        }
        if ( secondaryPatchIndex >= 0 ) {
            return;
        }

        final Patch primaryPatch = scene.patchList.get(primaryPatchIndex);
        if ( primaryPatch == null ) {
            return;
        }

        ArrayList<Patch> interactingPatches = new ArrayList<>();
        for ( int i = 0; i < interactionsToRender.size(); i++ ) {
            final RadianceHierarchyLink interaction = interactionsToRender.get(i);
            final Patch sourcePatch =
                interaction.getSource() == null ? null : view.getPatch(interaction.getSource());
            final Patch receiverPatch =
                interaction.getReceiver() == null ? null : view.getPatch(interaction.getReceiver());

            if ( sourcePatch != primaryPatch ) {
                GlutDebugPatchHierarchy.addPatchIfNotPresent(interactingPatches, sourcePatch);
            }
            if ( receiverPatch != primaryPatch ) {
                GlutDebugPatchHierarchy.addPatchIfNotPresent(interactingPatches, receiverPatch);
            }
        }

        if ( interactingPatches.size() <= 0 ) {
            return;
        }
        GL2 gl = Opengl.getCurrentGl();
        if ( gl == null ) {
            return;
        }

        RpkConfiguration interactingRenderOptions = new RpkConfiguration(renderOptions);
        interactingRenderOptions.getRendererConfiguration().setSurfaces(true);
        interactingRenderOptions.getRendererConfiguration().setWires(true);
        interactingRenderOptions.getRendererConfiguration().setWireColor(new ColorRgb(1.0, 1.0, 0.0));

        int[] previousDepthFunc = {GL.GL_LESS};
        gl.glGetIntegerv(GL.GL_DEPTH_FUNC, previousDepthFunc, 0);
        double[] previousLineWidth = {1.0};
        gl.glGetDoublev(GL.GL_LINE_WIDTH, previousLineWidth, 0);
        gl.glDepthFunc(GL.GL_LEQUAL);
        gl.glLineWidth(2.0f);

        for ( int i = 0; i < interactingPatches.size(); i++ ) {
            final RpkElement topLevelElement = RadianceHierarchyOpenGLRenderer.topLevelElement(scene, interactingPatches.get(i));
            if ( topLevelElement == null || topLevelElement.isCluster() ) {
                continue;
            }

            final int maxLevel = maxLevelFromElement(topLevelElement);
            final int clampedLevel = clampLevel(hierarchyLevel, maxLevel);
            renderElementAtLevel(view, topLevelElement, clampedLevel, interactingRenderOptions);
        }

        gl.glLineWidth((float)previousLineWidth[0]); // OpenGL has no double line width
        gl.glDepthFunc(previousDepthFunc[0]);
    }

    private static void drawSecondarySelectedPatchMarker(
        RadianceHierarchyView view,
        RpkElement topLevelElement,
        RpkConfiguration renderOptions,
        int hierarchyLevel)
    {
        if ( topLevelElement == null || renderOptions == null || topLevelElement.isCluster() ) {
            return;
        }
        GL2 gl = Opengl.getCurrentGl();
        if ( gl == null ) {
            return;
        }

        final int maxLevel = maxLevelFromElement(topLevelElement);
        final int secondaryHierarchyLevel = clampLevel(hierarchyLevel, maxLevel);

        RpkConfiguration secondaryRenderOptions = new RpkConfiguration(renderOptions);
        secondaryRenderOptions.getRendererConfiguration().setSurfaces(true);
        secondaryRenderOptions.getRendererConfiguration().setWires(true);
        secondaryRenderOptions.getRendererConfiguration().setWireColor(new ColorRgb(1.0, 1.0, 0.0));

        int[] previousDepthFunc = {GL.GL_LESS};
        gl.glGetIntegerv(GL.GL_DEPTH_FUNC, previousDepthFunc, 0);
        double[] previousLineWidth = {1.0};
        gl.glGetDoublev(GL.GL_LINE_WIDTH, previousLineWidth, 0);
        gl.glDepthFunc(GL.GL_LEQUAL);
        gl.glLineWidth(2.0f);

        renderElementAtLevel(view, topLevelElement, secondaryHierarchyLevel, secondaryRenderOptions);

        gl.glLineWidth((float)previousLineWidth[0]); // OpenGL has no double line width
        gl.glDepthFunc(previousDepthFunc[0]);
    }

    public static int maxLevelForSelectedPatch(Scene scene, int patchIndex) {
        final RpkElement topLevelElement = selectedPatchRoot(scene, patchIndex);
        return maxLevelFromElement(topLevelElement);
    }

    public static int maxLevelAcrossScene(Scene scene) {
        if ( scene == null || scene.patchList == null ) {
            return 0;
        }

        int maxLevel = 0;
        for ( int patchIndex = 0; patchIndex < scene.patchList.size(); patchIndex++ ) {
            final RpkElement topLevelElement = selectedPatchRoot(scene, patchIndex);
            final int patchMaxLevel = maxLevelFromElement(topLevelElement);
            if ( patchMaxLevel > maxLevel ) {
                maxLevel = patchMaxLevel;
            }
        }
        return maxLevel;
    }

    public static void renderSelectedPatchAtLevel(
        Scene scene,
        RpkConfiguration renderOptions,
        int primaryPatchIndex,
        int secondaryPatchIndex,
        int hierarchyLevel,
        ArrayList<RadianceHierarchyLink> interactionsToRender,
        double epsilon)
    {
        if ( renderOptions == null ) {
            return;
        }

        renderNonSelectedPatchesGray(
            scene,
            renderOptions,
            primaryPatchIndex,
            secondaryPatchIndex,
            interactionsToRender);

        final RadianceHierarchyView view = RadianceHierarchyOpenGLRenderer.hierarchyView(scene);
        final RpkElement primaryTopLevelElement = selectedPatchRoot(scene, primaryPatchIndex);
        if ( primaryTopLevelElement != null ) {
            final int maxLevel = maxLevelFromElement(primaryTopLevelElement);
            final int clampedLevel = clampLevel(hierarchyLevel, maxLevel);

            RpkConfiguration selectedRenderOptions = new RpkConfiguration(renderOptions);
            selectedRenderOptions.getRendererConfiguration().setSurfaces(true);
            selectedRenderOptions.getRendererConfiguration().setWires(true);

            renderElementAtLevel(view, primaryTopLevelElement, clampedLevel, selectedRenderOptions);
            drawSelectedPatchCenterMarker(view, primaryTopLevelElement, renderOptions, epsilon);
        }
    }

    public static void renderSecondarySelectedPatchMarker(
        Scene scene,
        RpkConfiguration renderOptions,
        int secondaryPatchIndex,
        int hierarchyLevel)
    {
        if ( scene == null || renderOptions == null ) {
            return;
        }

        final RpkElement secondaryTopLevelElement = selectedPatchRoot(scene, secondaryPatchIndex);
        drawSecondarySelectedPatchMarker(
            RadianceHierarchyOpenGLRenderer.hierarchyView(scene),
            secondaryTopLevelElement,
            renderOptions,
            hierarchyLevel);
    }
}
