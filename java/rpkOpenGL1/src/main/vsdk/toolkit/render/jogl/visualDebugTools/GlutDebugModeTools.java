package vsdk.toolkit.render.jogl.visualDebugTools;

public final class GlutDebugModeTools {
    private GlutDebugModeTools() {
    }

    public static GlutDebugMode nextMode(GlutDebugMode mode) {
        return GlutDebugModeTools.nextGlutDebugMode(mode);
    }

    public static String modeName(GlutDebugMode mode) {
        return GlutDebugModeTools.glutDebugModeName(mode);
    }

    private static GlutDebugMode nextGlutDebugMode(GlutDebugMode mode) {
        if ( mode == null ) {
            return GlutDebugMode.RADIANCE_SCENE;
        }
        switch ( mode ) {
            case RADIANCE_SCENE:
                return GlutDebugMode.ELEMENT_HIERARCHY;
            case ELEMENT_HIERARCHY:
                return GlutDebugMode.RADIANCE_SCENE;
            default:
                return GlutDebugMode.RADIANCE_SCENE;
        }
    }

    private static String glutDebugModeName(GlutDebugMode mode) {
        if ( mode == null ) {
            return "UNKNOWN";
        }
        switch ( mode ) {
            case RADIANCE_SCENE:
                return "RADIANCE_SCENE";
            case ELEMENT_HIERARCHY:
                return "ELEMENT_HIERARCHY";
            default:
                return "UNKNOWN";
        }
    }
}
