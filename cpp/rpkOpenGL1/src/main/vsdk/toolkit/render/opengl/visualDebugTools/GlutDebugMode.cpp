#include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugMode.h"

GlutDebugMode
GlutDebugModeTools::nextMode(GlutDebugMode mode) {
    return GlutDebugModeTools::nextGlutDebugMode(mode);
}

const char *
GlutDebugModeTools::modeName(GlutDebugMode mode) {
    return GlutDebugModeTools::glutDebugModeName(mode);
}

GlutDebugMode
GlutDebugModeTools::nextGlutDebugMode(GlutDebugMode mode) {
    switch ( mode ) {
        case GlutDebugMode::RADIANCE_SCENE:
            return GlutDebugMode::ELEMENT_HIERARCHY;
        case GlutDebugMode::ELEMENT_HIERARCHY:
            return GlutDebugMode::RADIANCE_SCENE;
        default:
            return GlutDebugMode::RADIANCE_SCENE;
    }
}

const char *
GlutDebugModeTools::glutDebugModeName(GlutDebugMode mode) {
    switch ( mode ) {
        case GlutDebugMode::RADIANCE_SCENE:
            return "RADIANCE_SCENE";
        case GlutDebugMode::ELEMENT_HIERARCHY:
            return "ELEMENT_HIERARCHY";
        default:
            return "UNKNOWN";
    }
}
