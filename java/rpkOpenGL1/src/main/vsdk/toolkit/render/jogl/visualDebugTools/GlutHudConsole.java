package vsdk.toolkit.render.jogl.visualDebugTools;

import com.jogamp.opengl.GL;
import com.jogamp.opengl.GL2;
import com.jogamp.opengl.GLContext;
import com.jogamp.opengl.fixedfunc.GLMatrixFunc;
import com.jogamp.opengl.util.gl2.GLUT;

public final class GlutHudConsole {
    private static final int HUD_CHAR_WIDTH = 9;
    private static final int HUD_LINE_HEIGHT = 15;
    private static final int HUD_PADDING_X = 4;
    private static final int HUD_PADDING_Y = 4;
    private static final int HUD_BASELINE_OFFSET = 12;
    private static final GLUT GLUT_HELPER = new GLUT();

    private GlutHudConsole() {
    }

    // Java adaptation: JOGL gives the GL of the current context instead of global GL calls
    private static GL2 currentGl() {
        GLContext currentContext = GLContext.getCurrent();
        if ( currentContext == null || currentContext.getGL() == null ) {
            return null;
        }
        try {
            return currentContext.getGL().getGL2();
        }
        catch ( RuntimeException e ) {
            return null;
        }
    }

    public static void printTextLine(
        String text,
        int textColumn,
        int textLine,
        int viewportWidth,
        int viewportHeight)
    {
        if ( text == null || viewportWidth <= 0 || viewportHeight <= 0 ) {
            return;
        }

        if ( textColumn < 0 ) {
            textColumn = 0;
        }
        if ( textLine < 0 ) {
            textLine = 0;
        }

        GL2 gl = currentGl();
        if ( gl == null ) {
            return;
        }

        gl.glMatrixMode(GLMatrixFunc.GL_PROJECTION);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glOrtho(0.0, (double)viewportWidth, (double)viewportHeight, 0.0, -1.0, 1.0);

        gl.glMatrixMode(GLMatrixFunc.GL_MODELVIEW);
        gl.glPushMatrix();
        gl.glLoadIdentity();

        gl.glDisable(GL.GL_DEPTH_TEST);
        gl.glColor3d(1.0, 1.0, 0.0);

        final int x = HUD_PADDING_X + textColumn * HUD_CHAR_WIDTH;
        final int y = HUD_PADDING_Y + textLine * HUD_LINE_HEIGHT + HUD_BASELINE_OFFSET;
        gl.glRasterPos2i(x, y);

        for ( int i = 0; i < text.length(); i++ ) {
            GLUT_HELPER.glutBitmapCharacter(GLUT.BITMAP_9_BY_15, text.charAt(i));
        }

        gl.glPopMatrix();
        gl.glMatrixMode(GLMatrixFunc.GL_PROJECTION);
        gl.glPopMatrix();
        gl.glMatrixMode(GLMatrixFunc.GL_MODELVIEW);
    }
}
