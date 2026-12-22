package vsdk.toolkit.render.jogl.visualDebugTools;

import vsdk.toolkit.environment.geometry.elements.Numeric;
import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GLAutoDrawable;
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLException;
import com.jogamp.opengl.GLEventListener;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLJPanel;
import java.awt.BorderLayout;
import java.awt.Dimension;
import java.awt.Frame;
import java.awt.GraphicsDevice;
import java.awt.GraphicsEnvironment;
import java.awt.MouseInfo;
import java.awt.Point;
import java.awt.PointerInfo;
import java.awt.Rectangle;
import java.awt.event.ComponentAdapter;
import java.awt.event.ComponentEvent;
import java.awt.event.KeyAdapter;
import java.awt.event.KeyEvent;
import java.awt.event.MouseAdapter;
import java.awt.event.MouseEvent;
import java.awt.event.MouseMotionAdapter;
import java.util.ArrayList;
import java.util.Locale;
import java.util.concurrent.CountDownLatch;
import javax.swing.JFrame;
import javax.swing.SwingUtilities;
import javax.swing.WindowConstants;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.render.jogl.Opengl;
import vsdk.toolkit.render.jogl.RadianceHierarchyOpenGLRenderer;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.WindowGeometry;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.scene.RadianceHierarchyLink;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.Scene;

public final class GlutDebugTools implements GLEventListener {
    private static final char ESCAPE_KEY = 27;
    private final GlutDebugToolsModel model;
    private int cachedPrimaryPatchIndex;
    private int cachedSecondaryPatchIndex;
    private int cachedPrimaryHierarchyLevel;
    private boolean forcePrimaryPatchInteractionsRefresh;
    private ArrayList<RadianceHierarchyLink> cachedInteractionsForPrimaryPatch;
    private JFrame frame;
    private GLJPanel panel;
    private GLCapabilities panelCapabilities;
    private final CountDownLatch closeLatch = new CountDownLatch(1);
    private boolean fullscreenTransitionInProgress = false;
    private int suppressedWindowClosedEvents = 0;
    private boolean shutdownInProgress = false;

    public GlutDebugTools(GlutDebugToolsModel initialModel) {
        model = initialModel;
        cachedPrimaryPatchIndex = -2;
        cachedSecondaryPatchIndex = -2;
        cachedPrimaryHierarchyLevel = -1;
        forcePrimaryPatchInteractionsRefresh = false;
        cachedInteractionsForPrimaryPatch = null;
        model.selectedHierarchyLevel = GlutDebugPatchHierarchy.maxLevelAcrossScene(model.scene);
    }

    private static boolean isElementInHierarchy(
        RpkElement hierarchyRoot,
        RpkElement candidateElement)
    {
        if ( hierarchyRoot == null || candidateElement == null ) {
            return false;
        }
        if ( hierarchyRoot == candidateElement ) {
            return true;
        }
        if ( hierarchyRoot.getRegularSubElements() == null ) {
            return false;
        }

        for ( int i = 0; i < 4; i++ ) {
            RpkElement child = hierarchyRoot.getRegularSubElements()[i];
            if ( child != null && GlutDebugTools.isElementInHierarchy(child, candidateElement) ) {
                return true;
            }
        }
        return false;
    }

    private static void addInteractionsFromElementLevel(
        RadianceHierarchyView view,
        RpkElement element,
        int hierarchyLevel,
        ArrayList<RadianceHierarchyLink> interactions)
    {
        if ( view == null || element == null || interactions == null ) {
            return;
        }

        if ( hierarchyLevel <= 0 || element.getRegularSubElements() == null ) {
            for ( int i = 0; i < view.getNumberOfLinks(element); i++ ) {
                final RadianceHierarchyLink interaction = view.getLink(element, i);
                if ( interaction.getId() >= 0 && interaction.getReceiver() == element ) {
                    GlutDebugTools.addInteractionIfNotPresent(interactions, interaction);
                }
            }
            return;
        }

        for ( int i = 0; i < 4; i++ ) {
            RpkElement child = element.getRegularSubElements()[i];
            if ( child != null ) {
                GlutDebugTools.addInteractionsFromElementLevel(view, child, hierarchyLevel - 1, interactions);
            }
        }
    }

    private void clearCachedPrimaryPatchInteractions() {
        cachedInteractionsForPrimaryPatch = null;
    }

    private static void addInteractionIfNotPresent(
        ArrayList<RadianceHierarchyLink> interactions,
        RadianceHierarchyLink interaction)
    {
        if ( interactions == null ) {
            return;
        }

        for ( int i = 0; i < interactions.size(); i++ ) {
            if ( interactions.get(i).getId() == interaction.getId() ) {
                return;
            }
        }

        interactions.add(interaction);
    }

    private ArrayList<RadianceHierarchyLink> getInteractionsWherePatchParticipateAsSourceOrAsReceiver(
        Patch patch,
        Patch secondaryPatch,
        int selectedHierarchyLevel)
    {
        ArrayList<RadianceHierarchyLink> interactions = new ArrayList<>();
        if ( patch == null ) {
            return interactions;
        }
        final RadianceHierarchyView view = RadianceHierarchyOpenGLRenderer.hierarchyView(model.scene);
        final RpkElement topLevelElement = RadianceHierarchyOpenGLRenderer.topLevelElement(model.scene, patch);
        if ( topLevelElement == null ) {
            return interactions;
        }

        int clampedLevel = selectedHierarchyLevel;
        if ( clampedLevel < 0 ) {
            clampedLevel = 0;
        }
        final int maxLevel = GlutDebugPatchHierarchy.maxLevelFromElement(topLevelElement);
        if ( clampedLevel > maxLevel ) {
            clampedLevel = maxLevel;
        }

        GlutDebugTools.addInteractionsFromElementLevel(view, topLevelElement, clampedLevel, interactions);
        if ( secondaryPatch == null ) {
            return interactions;
        }

        final RpkElement secondaryTopLevelElement = RadianceHierarchyOpenGLRenderer.topLevelElement(model.scene, secondaryPatch);
        if ( secondaryTopLevelElement == null ) {
            interactions = new ArrayList<>();
            return interactions;
        }

        ArrayList<RadianceHierarchyLink> filteredInteractions = new ArrayList<>();
        for ( int i = 0; i < interactions.size(); i++ ) {
            final RadianceHierarchyLink interaction = interactions.get(i);
            if ( GlutDebugTools.isElementInHierarchy(secondaryTopLevelElement, interaction.getSource())
                 || GlutDebugTools.isElementInHierarchy(secondaryTopLevelElement, interaction.getReceiver()) ) {
                GlutDebugTools.addInteractionIfNotPresent(filteredInteractions, interaction);
            }
        }

        return filteredInteractions;
    }

    private void updateCachedPrimaryPatchInteractions(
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
             || model.scene == null
             || model.scene.patchList == null
             || selectedPatchIndex >= model.scene.patchList.size() ) {
            return;
        }

        Patch secondaryPatch = null;
        if ( secondarySelectedPatchIndex >= 0 && secondarySelectedPatchIndex < model.scene.patchList.size() ) {
            secondaryPatch = model.scene.patchList.get(secondarySelectedPatchIndex);
        }

        final Patch selectedPatch = model.scene.patchList.get(selectedPatchIndex);
        cachedInteractionsForPrimaryPatch = getInteractionsWherePatchParticipateAsSourceOrAsReceiver(
            selectedPatch,
            secondaryPatch,
            selectedHierarchyLevel);
    }

    private GLJPanel createConfiguredPanel() {
        if ( panelCapabilities == null ) {
            GLProfile profile = GLProfile.get(GLProfile.GL2);
            panelCapabilities = new GLCapabilities(profile);
        }

        GLJPanel newPanel = new GLJPanel(panelCapabilities);
        newPanel.setPreferredSize(new Dimension(model.width, model.height));
        newPanel.setFocusable(true);
        newPanel.addGLEventListener(this);

        newPanel.addKeyListener(new KeyAdapter() {
            @Override
            public void keyTyped(KeyEvent e) {
                char c = e.getKeyChar();
                if ( c != KeyEvent.CHAR_UNDEFINED ) {
                    keypressCallback(c, Numeric.EPSILON);
                }
            }

            @Override
            public void keyPressed(KeyEvent e) {
                if ( e.getKeyCode() != KeyEvent.VK_UNDEFINED ) {
                    extendedKeypressCallback(e.getKeyCode());
                }
            }
        });

        newPanel.addMouseListener(new MouseAdapter() {
            @Override
            public void mousePressed(MouseEvent e) {
                mouseButtonCallback(e.getButton(), MouseEvent.MOUSE_PRESSED, e.getX(), e.getY(), e.isShiftDown(), Numeric.EPSILON);
            }

            @Override
            public void mouseReleased(MouseEvent e) {
                mouseButtonCallback(e.getButton(), MouseEvent.MOUSE_RELEASED, e.getX(), e.getY(), e.isShiftDown(), Numeric.EPSILON);
            }
        });

        newPanel.addMouseMotionListener(new MouseMotionAdapter() {
            @Override
            public void mouseDragged(MouseEvent e) {
                mouseMotionCallback(e.getX(), e.getY(), Numeric.EPSILON);
            }
        });

        return newPanel;
    }

    private void syncModelSizeFromDrawable(GLAutoDrawable drawable, double epsilon) {
        if ( drawable == null ) {
            return;
        }
        int drawableWidth = drawable.getSurfaceWidth();
        int drawableHeight = drawable.getSurfaceHeight();
        int oldWidth = model.width;
        int oldHeight = model.height;
        resizeCallback(drawableWidth, drawableHeight);
        if ( oldWidth != model.width || oldHeight != model.height ) {
            // Keep camera projection parameters coherent with the active GL viewport.
            syncCameraToViewport(epsilon);
        }
    }

    private void resizeCallback(int newWidth, int newHeight) {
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

    private void syncCameraToViewport(double epsilon) {
        if ( model.scene == null || model.scene.camera == null ) {
            return;
        }
        if ( model.width <= 0 || model.height <= 0 ) {
            return;
        }

        Camera camera = model.scene.camera;
        if ( (int)camera.getViewportXSize() == model.width
             && (int)camera.getViewportYSize() == model.height ) {
            return;
        }

        camera.updateViewportResize(model.width, model.height);
    }

    private static void printElementHierarchy(RadianceHierarchyView view, RpkElement element, int level) {
        switch ( level ) {
            case 0:
                break;
            case 1:
                System.out.printf("  - ");
                break;
            case 2:
                System.out.printf("    . ");
                break;
            default:
                System.out.printf("      (%d) ", level);
                for ( int i = 3; i < level; i++ ) {
                    System.out.printf(" ");
                }
                System.out.printf("-> ");
                break;
        }
        final ColorRgb sourceRadiance = view.getRadiance(element);
        final boolean hasRadiance = sourceRadiance != null;
        final ColorRgb radiance = hasRadiance
            ? new ColorRgb(sourceRadiance.getR(), sourceRadiance.getG(), sourceRadiance.getB())
            : new ColorRgb(0.0, 0.0, 0.0);
        final long numberOfInteractions = view.getNumberOfLinks(element);

        if ( element.getRegularSubElements() == null ) {
            if ( !hasRadiance ) {
                System.out.printf("Child element no radiance\n");
            }
            else {
                System.out.printf(Locale.US, "Child element radiance <%.4f, %.4f, %.4f>, interactions: %d\n",
                   radiance.getR(), radiance.getG(), radiance.getB(), numberOfInteractions);
            }
        }
        else {
            if ( !hasRadiance ) {
                System.out.printf("Container element no radiance\n");
            }
            else {
                System.out.printf(Locale.US, "Container element radiance <%.4f, %.4f, %.4f>, interactions: %d\n",
                   radiance.getR(), radiance.getG(), radiance.getB(), numberOfInteractions);
            }
            for ( int i = 0; i < 4; i++ ) {
                RpkElement child = element.getRegularSubElements()[i];
                if ( child != null ) {
                    printElementHierarchy(view, child, level + 1);
                }
            }
        }
    }

    private void printElementHierarchyForPatch(Scene scene, int patchIndex) {
        System.out.printf("================================================================================\n");
        if ( patchIndex < 0 || scene.patchList == null || patchIndex >= scene.patchList.size() ) {
            return;
        }
        final Patch patch = scene.patchList.get(patchIndex);
        final RpkElement element = RadianceHierarchyOpenGLRenderer.topLevelElement(scene, patch);
        if ( element == null ) {
            return;
        }
        System.out.printf("Element hierarchy for patch[%d] %d\n", patchIndex, patch.getId());
        printElementHierarchy(RadianceHierarchyOpenGLRenderer.hierarchyView(scene), element, 0);
    }

    private void postRedisplay() {
        if ( panel == null || fullscreenTransitionInProgress ) {
            return;
        }

        SwingUtilities.invokeLater(() -> {
            if ( panel == null || fullscreenTransitionInProgress || !panel.isDisplayable() ) {
                return;
            }
            try {
                panel.display();
            }
            catch ( GLException e ) {
                // During AWT fullscreen transitions JOGL may temporarily lose the current context.
                // Ignore this transient state; a subsequent repaint will recover.
            }
        });
    }

    private void keypressCallback(char keyChar, double epsilon) {
        if ( keyChar == ESCAPE_KEY ) {
            leaveGlutGui();
            return;
        }
        if ( GlutDebugToolsKeyControl.handleKeypress(
                 keyChar,
                 model,
                 this::printElementHierarchyForPatch,
                 epsilon) ) {
            if ( keyChar == ' ' ) {
                forcePrimaryPatchInteractionsRefresh = true;
            }
            applyFullscreenStateIfNeeded();
            postRedisplay();
        }
    }

    /**
    Ends the GUI: the window is closed and executeGlutGui returns to its
    caller, which owns the application state and decides how the program ends
    */
    private void leaveGlutGui() {
        if ( shutdownInProgress ) {
            return;
        }
        shutdownInProgress = true;

        SwingUtilities.invokeLater(() -> {
            try {
                if ( panel != null ) {
                    try {
                        panel.destroy();
                    }
                    catch ( RuntimeException e ) {
                        // Best effort cleanup before closing the window.
                    }
                }
                if ( frame != null ) {
                    frame.dispose();
                }
            }
            finally {
                closeLatch.countDown();
            }
        });
    }

    private void extendedKeypressCallback(int keyCode) {
        if ( GlutDebugToolsKeyControl.handleExtendedKeypress(keyCode, model) ) {
            postRedisplay();
        }
    }

    private void mouseButtonCallback(int button, int state, int x, int y, boolean shiftDown, double epsilon) {
        syncModelSizeFromDrawable(panel, epsilon);
        syncCameraToViewport(epsilon);
        int[] drawablePoint = mousePointInDrawablePixels(x, y);
        if ( GlutDebugToolsMouseControl.handleMouseButton(
                button,
                state,
                drawablePoint[0],
                drawablePoint[1],
                shiftDown,
                model, epsilon) ) {
            postRedisplay();
        }
    }

    private void mouseMotionCallback(int x, int y, double epsilon) {
        syncModelSizeFromDrawable(panel, epsilon);
        syncCameraToViewport(epsilon);
        int[] drawablePoint = mousePointInDrawablePixels(x, y);
        if ( GlutDebugToolsMouseControl.handleMouseMotion(drawablePoint[0], drawablePoint[1], model, epsilon) ) {
            postRedisplay();
        }
    }

    private static int clampToSurface(int value, int surfaceSize) {
        if ( surfaceSize <= 0 ) {
            return 0;
        }
        if ( value < 0 ) {
            return 0;
        }
        if ( value >= surfaceSize ) {
            return surfaceSize - 1;
        }
        return value;
    }

    private static int scaleToSurface(int value, int componentSize, int surfaceSize) {
        if ( componentSize <= 0 || surfaceSize <= 0 ) {
            return 0;
        }
        if ( componentSize == surfaceSize ) {
            return value;
        }

        double scaled = ((double)value + 0.5) * ((double)surfaceSize / (double)componentSize) - 0.5;
        return (int)Math.round(scaled);
    }

    private int[] mousePointInDrawablePixels(int awtX, int awtY) {
        int surfaceWidth = model.width;
        int surfaceHeight = model.height;
        int componentWidth = surfaceWidth;
        int componentHeight = surfaceHeight;

        if ( panel != null ) {
            int panelSurfaceWidth = panel.getSurfaceWidth();
            int panelSurfaceHeight = panel.getSurfaceHeight();
            if ( panelSurfaceWidth > 0 ) {
                surfaceWidth = panelSurfaceWidth;
            }
            if ( panelSurfaceHeight > 0 ) {
                surfaceHeight = panelSurfaceHeight;
            }

            componentWidth = panel.getWidth();
            componentHeight = panel.getHeight();
            if ( componentWidth <= 0 ) {
                componentWidth = surfaceWidth;
            }
            if ( componentHeight <= 0 ) {
                componentHeight = surfaceHeight;
            }
        }

        int mappedX = scaleToSurface(awtX, componentWidth, surfaceWidth);
        int mappedY = scaleToSurface(awtY, componentHeight, surfaceHeight);
        mappedX = clampToSurface(mappedX, surfaceWidth);
        mappedY = clampToSurface(mappedY, surfaceHeight);
        return new int[] {mappedX, mappedY};
    }

    private void applyFullscreenStateIfNeeded() {
        if ( frame == null || model.fullScreen == model.fullScreenApplied || fullscreenTransitionInProgress ) {
            return;
        }

        fullscreenTransitionInProgress = true;
        GraphicsDevice device = fullscreenTargetDevice();
        try {
            // Frame recreation is required by AWT when changing decoration/fullscreen state.
            // During this transition, temporary close events must not terminate the application.
            suppressedWindowClosedEvents++;

            if ( panel != null ) {
                frame.getContentPane().remove(panel);
                try {
                    panel.destroy();
                }
                catch ( RuntimeException e ) {
                    // Best effort cleanup of native GL resources before recreating the drawable.
                }
                panel = null;
            }

            frame.dispose();
            frame.setUndecorated(model.fullScreen);
            if ( model.fullScreen ) {
                device.setFullScreenWindow(frame);
                model.fullScreenApplied = true;
            }
            else {
                device.setFullScreenWindow(null);
                frame.setLocation(0, 0);
                frame.setSize(model.windowedWidth, model.windowedHeight);
                model.fullScreenApplied = false;
            }

            panel = createConfiguredPanel();
            frame.add(panel, BorderLayout.CENTER);
            frame.setVisible(true);
            frame.validate();
            if ( panel != null ) {
                panel.requestFocusInWindow();
                panel.display();
            }
        }
        catch ( RuntimeException e ) {
            // Keep the app alive even if platform fullscreen integration fails.
            System.err.println("ERROR: Unable to switch fullscreen mode on this platform.");
        }
        finally {
            fullscreenTransitionInProgress = false;
        }
    }

    private GraphicsDevice fullscreenTargetDevice() {
        GraphicsEnvironment environment = GraphicsEnvironment.getLocalGraphicsEnvironment();
        GraphicsDevice[] devices = environment.getScreenDevices();
        if ( devices == null || devices.length == 0 ) {
            return environment.getDefaultScreenDevice();
        }

        Point pointerLocation = null;
        try {
            PointerInfo pointerInfo = MouseInfo.getPointerInfo();
            if ( pointerInfo != null ) {
                pointerLocation = pointerInfo.getLocation();
            }
        }
        catch ( RuntimeException e ) {
            // Fall back to the default device when pointer info is unavailable.
        }

        if ( pointerLocation != null ) {
            for ( GraphicsDevice candidate : devices ) {
                Rectangle bounds = candidate.getDefaultConfiguration().getBounds();
                if ( bounds.contains(pointerLocation) ) {
                    return candidate;
                }
            }
        }

        return environment.getDefaultScreenDevice();
    }

    @Override
    public void init(GLAutoDrawable drawable) {
        syncModelSizeFromDrawable(drawable, Numeric.EPSILON);
        if ( drawable == null || drawable.getGL() == null ) {
            return;
        }
        GL2 gl = drawable.getGL().getGL2();
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glDisable(GL2.GL_LIGHTING);
    }

    @Override
    public void dispose(GLAutoDrawable drawable) {
    }

    @Override
    public void display(GLAutoDrawable drawable) {
        // JOGL callback: the GLUT callback bridges of the C++ port pass Numeric::EPSILON
        final double epsilon = Numeric.EPSILON;
        if ( model.scene == null || model.renderOptions == null ) {
            return;
        }
        if ( drawable == null || drawable.getGL() == null ) {
            return;
        }

        syncModelSizeFromDrawable(drawable, epsilon);
        syncCameraToViewport(epsilon);

        GL2 gl;
        try {
            gl = drawable.getGL().getGL2();
        }
        catch ( RuntimeException e ) {
            return;
        }
        Opengl.setCurrentGl(gl);

        gl.glClear(GL.GL_COLOR_BUFFER_BIT | GL.GL_DEPTH_BUFFER_BIT);
        gl.glEnable(GL.GL_DEPTH_TEST);
        gl.glViewport(0, 0, drawable.getSurfaceWidth(), drawable.getSurfaceHeight());

        int totalElements = 0;
        int selectedPatchIndex = -1;
        int secondarySelectedPatchIndex = -1;
        if ( model.debugState != null ) {
            selectedPatchIndex = model.debugState.primarySelectedPatch;
            secondarySelectedPatchIndex = model.debugState.selectedSelectedPatch;
        }

        if ( selectedPatchIndex < -1 ) {
            selectedPatchIndex = -1;
        }
        if ( secondarySelectedPatchIndex < -1 ) {
            secondarySelectedPatchIndex = -1;
        }

        if ( model.scene.patchList != null ) {
            totalElements = model.scene.patchList.size();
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

        if ( model.mode == GlutDebugMode.RADIANCE_SCENE ) {
            // Keep filled rasterization in radiance scene; outlines are handled by RenderOptions.
            // Forcing GL_LINE here can collapse visual output to sparse edge artifacts.
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
            Opengl.openGlRenderScene(
                model.scene,
                model.radianceMethod,
                model.toneMapOptions,
                model.renderOptions,
                epsilon,
                model.debugState);
        }
        else if ( model.mode == GlutDebugMode.ELEMENT_HIERARCHY ) {
            gl.glPolygonMode(GL.GL_FRONT_AND_BACK, GL2.GL_FILL);
            Opengl.openGlRenderSetCamera(model.scene.camera, model.scene.geometryList, epsilon);
            gl.glPushMatrix();
            Opengl.openGlApplyDebugSceneRotation(model.scene, model.debugState, epsilon);
            GlutDebugPatchHierarchy.renderSelectedPatchAtLevel(
                model.scene,
                model.renderOptions,
                selectedPatchIndex,
                secondarySelectedPatchIndex,
                model.selectedHierarchyLevel,
                cachedInteractionsForPrimaryPatch,
                epsilon);
            GlutDebugPatchHierarchy.renderSecondarySelectedPatchMarker(
                model.scene,
                model.renderOptions,
                secondarySelectedPatchIndex,
                model.selectedHierarchyLevel);
            GlutDebugPatchHierarchy.renderInteractingPatchesAtLevelIfNoSecondary(
                model.scene,
                model.renderOptions,
                selectedPatchIndex,
                secondarySelectedPatchIndex,
                model.selectedHierarchyLevel,
                cachedInteractionsForPrimaryPatch);
            GlutDebugPatchHierarchy.renderInteractionBetweenSelected(
                model.scene,
                selectedPatchIndex,
                secondarySelectedPatchIndex,
                cachedInteractionsForPrimaryPatch);
            gl.glPopMatrix();
        }

        GlutHudConsole.printTextLine(
            "MODE: " + GlutDebugModeTools.modeName(model.mode) + " [m]",
            0,
            0,
            model.width,
            model.height);

        String selectedElementText;
        if ( selectedPatchIndex >= 0 ) {
            selectedElementText = String.format("Element %d/%d [1, 2, mouse click]", selectedPatchIndex + 1, totalElements);
        }
        else {
            selectedElementText = String.format("Element none/%d [1, 2, mouse click]", totalElements);
        }
        GlutHudConsole.printTextLine(selectedElementText, 0, 1, model.width, model.height);

        if ( model.mode == GlutDebugMode.ELEMENT_HIERARCHY ) {
            String secondaryText;
            if ( secondarySelectedPatchIndex >= 0 ) {
                secondaryText = String.format(
                    "Secondary element %d/%d [5, 6, shift-click]",
                    secondarySelectedPatchIndex + 1,
                    totalElements);
            }
            else {
                secondaryText = String.format("Secondary element none/%d [5, 6, shift-click]", totalElements);
            }
            GlutHudConsole.printTextLine(secondaryText, 0, 2, model.width, model.height);

            int maxHierarchyLevel = 0;
            if ( selectedPatchIndex >= 0 && model.scene != null ) {
                maxHierarchyLevel = GlutDebugPatchHierarchy.maxLevelForSelectedPatch(model.scene, selectedPatchIndex);
            }

            int currentHierarchyLevel = model.selectedHierarchyLevel;
            if ( currentHierarchyLevel < 0 ) {
                currentHierarchyLevel = 0;
            }
            if ( currentHierarchyLevel > maxHierarchyLevel ) {
                currentHierarchyLevel = maxHierarchyLevel;
            }

            String currentLevelLabel;
            if ( selectedPatchIndex < 0 ) {
                currentLevelLabel = "none";
            }
            else if ( currentHierarchyLevel == 0 ) {
                currentLevelLabel = "base";
            }
            else {
                currentLevelLabel = Integer.toString(currentHierarchyLevel);
            }

            String subdivisionText = String.format(
                "Patch subdivision level: %s/%d",
                currentLevelLabel,
                maxHierarchyLevel);
            GlutHudConsole.printTextLine(subdivisionText, 0, 3, model.width, model.height);

            int primaryInteractionCount = 0;
            if ( selectedPatchIndex >= 0 && cachedInteractionsForPrimaryPatch != null ) {
                primaryInteractionCount = cachedInteractionsForPrimaryPatch.size();
            }

            String primaryInteractionsText;
            if ( selectedPatchIndex >= 0 ) {
                primaryInteractionsText = String.format(
                    "Primary element Iteration: %d",
                    primaryInteractionCount);
            }
            else {
                primaryInteractionsText = "Primary element Iteration: none";
            }
            GlutHudConsole.printTextLine(primaryInteractionsText, 0, 4, model.width, model.height);
        }
    }

    @Override
    public void reshape(GLAutoDrawable drawable, int x, int y, int width, int height) {
        // JOGL callback: the GLUT callback bridges of the C++ port pass Numeric::EPSILON
        final double epsilon = Numeric.EPSILON;
        syncModelSizeFromDrawable(drawable, epsilon);
        syncCameraToViewport(epsilon);
    }

    /**
    Runs the GUI until the escape key is pressed or the window is closed.
    The frame takes the size, place, title and initial state of the window
    system options; AWT can not open another display, so -display is
    reported and ignored.
    @param programName the name of the program in the messages
    @param windowOptions the window system options of the command line
    */
    public void executeGlutGui(String programName, WindowSystemOptions windowOptions) {
        model.fullScreenApplied = false;
        if ( windowOptions.isDisplayGiven() ) {
            Logger.reportMessage(null, Logger.WARNING, programName,
                "option '-display' is not supported by AWT (the Java virtual machine reads DISPLAY when it "
                + "starts), ignored");
        }
        model.width = windowOptions.getWindowWidth();
        model.height = windowOptions.getWindowHeight();

        Runnable createUi = () -> {
            GLProfile profile = GLProfile.get(GLProfile.GL2);
            panelCapabilities = new GLCapabilities(profile);
            panel = createConfiguredPanel();

            frame = new JFrame(windowOptions.getWindowTitle());
            frame.setLayout(new BorderLayout());
            frame.add(panel, BorderLayout.CENTER);
            frame.setSize(model.width, model.height);
            final WindowGeometry geometry = windowOptions.getGeometry();
            int x = 0;
            int y = 0;
            if ( geometry.isPositionGiven() ) {
                final Rectangle screen = frame.getGraphicsConfiguration().getBounds();
                x = screen.x + geometry.resolveX(screen.width, model.width, 0);
                y = screen.y + geometry.resolveY(screen.height, model.height, 0);
            }
            frame.setLocation(x, y);
            if ( windowOptions.isIconic() ) {
                frame.setExtendedState(frame.getExtendedState() | Frame.ICONIFIED);
            }
            frame.setDefaultCloseOperation(WindowConstants.DISPOSE_ON_CLOSE);
            frame.addComponentListener(new ComponentAdapter() {
                @Override
                public void componentResized(ComponentEvent e) {
                    resizeCallback(panel.getWidth(), panel.getHeight());
                }
            });
            frame.addWindowListener(new java.awt.event.WindowAdapter() {
                @Override
                public void windowClosed(java.awt.event.WindowEvent e) {
                    if ( suppressedWindowClosedEvents > 0 ) {
                        suppressedWindowClosedEvents--;
                        return;
                    }
                    if ( fullscreenTransitionInProgress ) {
                        return;
                    }
                    closeLatch.countDown();
                }
            });

            frame.setVisible(true);
            panel.requestFocusInWindow();
            panel.display();
        };

        try {
            if ( SwingUtilities.isEventDispatchThread() ) {
                createUi.run();
            }
            else {
                SwingUtilities.invokeAndWait(createUi);
            }
            closeLatch.await();
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
            printGraphicsSetupError();
        }
        catch ( Exception e ) {
            printGraphicsSetupError();
        }
    }

    private static void printGraphicsSetupError() {
        System.err.println("ERROR: Unable to start the JOGL debug UI. Please check your graphics setup.");
        System.err.println("If you are running on X11, make sure DISPLAY is set and your session has the required permissions.");
    }
}
