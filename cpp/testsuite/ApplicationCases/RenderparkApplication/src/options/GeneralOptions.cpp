#include "vsdk/toolkit/scene/builder/ConstantColorBackground.h"
#include "options/GeneralOptions.h"

#ifdef RAYTRACING_ENABLED
const CommandLineChoice GeneralOptions::RADIANCE_METHODS[] = {
    {"galerkin", GALERKIN, "Galerkin radiosity"},
    {"discontinuity-meshing", DISCONTINUITY_MESHING, "Hierarchical radiosity with discontinuity meshing"},
    {"stochastic-jacobi", STOCHASTIC_JACOBI, "Stochastic Jacobi radiosity"},
    {"random-walk", RANDOM_WALK, "Random walk radiosity"},
    {"photon-map", PHOTON_MAP, "Photon map"}
};
const int GeneralOptions::RADIANCE_METHOD_COUNT = 5;
#else
const CommandLineChoice GeneralOptions::RADIANCE_METHODS[] = {
    {"galerkin", GALERKIN, "Galerkin radiosity"},
    {"discontinuity-meshing", DISCONTINUITY_MESHING, "Hierarchical radiosity with discontinuity meshing"}
};
const int GeneralOptions::RADIANCE_METHOD_COUNT = 2;
#endif

// The names in the second column of the comments are the ones of Raytrace::rayTraceCreate
const CommandLineChoice GeneralOptions::RAYTRACING_METHODS[] = {
    {"none", NO_RAYTRACING, "No pixel-based radiance computation"},
    {"ray-casting", RAY_CASTING, "Ray casting of the radiance solution"},
    {"ray-matting", RAY_MATTING, "Ray matting"},
    {"stochastic-raytracing", STOCHASTIC_RAYTRACING, "Stochastic raytracing and final gathers"},
    {"bidirectional-path-tracing", BIDIRECTIONAL_PATH_TRACING, "Bidirectional path tracing"}
};

#ifdef RAYTRACING_ENABLED
const char *const GeneralOptions::THREADS_DESCRIPTION = "Threads of --galerkin-iteration-method parallel-jacobi and "
    "of --radiance-method discontinuity-meshing (0: one per processor) and of the final pass of --raytracing-method stochastic-raytracing over a random walk "
    "solution (0 or 1: none).";
#else
const char *const GeneralOptions::THREADS_DESCRIPTION = "Threads of --galerkin-iteration-method parallel-jacobi and "
    "of --radiance-method discontinuity-meshing (0: one per processor).";
#endif

const CommandLineChoice GeneralOptions::SCENE_ACCELERATIONS[] = {
    {"wald2007", WALD2007_ACCELERATION, "Binned SAH bounding volume hierarchy"},
    {"voxel", VOXEL_ACCELERATION, "RenderPark's voxel grid"},
    {"bruteforce", BRUTE_FORCE_ACCELERATION, "No spatial index: every patch is tested"}
};

GeneralOptions::GeneralOptions():
    CommandLineOptionGroup("general", "General options"),
    width("width", "N", "Width of the images, in pixels.", 1920),
    height("height", "N", "Height of the images, in pixels.", 1080),
    lightQuarterCircleDivs("quarter-circle-divisions-lights", "N",
        "Segments of a quarter circle when the MGF curved surfaces of emitting materials (lights) are "
        "tessellated. With other divisions than the reflectors' ones, a light keeps the power it has with "
        "those.", 4),
    reflectorQuarterCircleDivs("quarter-circle-divisions-reflectors", "N",
        "Segments of a quarter circle when the MGF curved surfaces of the other materials (reflectors) are "
        "tessellated.", 4),
    forceOneSided("force-one-sided", "Take every MGF surface as one-sided.", true, true),
    monochrome("monochrome", "Convert the colors of the MGF materials to gray.", false, false),
#ifdef OPEN_GL_ENABLED
    visualDebugger("visual-debugger", "Open the interactive OpenGL viewer after the computation.", false, false),
#endif
    sceneAcceleration("scene-acceleration", "METHOD", "Spatial index of the ray queries against the scene.",
        SCENE_ACCELERATIONS, SCENE_ACCELERATION_COUNT, WALD2007_ACCELERATION),
    backgroundColor("background-color", "R G B", "Color of a uniform background; without it there is no "
        "background."),
    threads("threads", "N", THREADS_DESCRIPTION, 0),
    radianceMethodOption("radiance-method", "METHOD", "Method of the radiance (world space) solution.",
        RADIANCE_METHODS, RADIANCE_METHOD_COUNT, GALERKIN)
#ifdef RAYTRACING_ENABLED
    ,
    raytracingMethodOption("raytracing-method", "METHOD", "Method of the pixel-based radiance computation.",
        RAYTRACING_METHODS, RAYTRACING_METHOD_COUNT, NO_RAYTRACING)
#endif
{
    width.setMinimum(1);
    height.setMinimum(1);
    lightQuarterCircleDivs.setMinimum(1);
    reflectorQuarterCircleDivs.setMinimum(1);
    backgroundColor.setRange(0.0, 1.0);
    threads.setMinimum(0);
    radianceMethodOption.setRequired();
    addOption(width);
    addOption(height);
    addOption(lightQuarterCircleDivs);
    addOption(reflectorQuarterCircleDivs);
    addOption(forceOneSided);
    addOption(monochrome);
#ifdef OPEN_GL_ENABLED
    addOption(visualDebugger);
#endif
    addOption(sceneAcceleration);
    addOption(backgroundColor);
    addOption(threads);
    addOption(radianceMethodOption);
#ifdef RAYTRACING_ENABLED
    addOption(raytracingMethodOption);
#endif
}

int
GeneralOptions::getWidth() const {
    return width.getValue();
}

int
GeneralOptions::getHeight() const {
    return height.getValue();
}

int
GeneralOptions::getLightQuarterCircleDivs() const {
    return lightQuarterCircleDivs.getValue();
}

int
GeneralOptions::getReflectorQuarterCircleDivs() const {
    return reflectorQuarterCircleDivs.getValue();
}

bool
GeneralOptions::isForceOneSided() const {
    return forceOneSided.getValue();
}

bool
GeneralOptions::isMonochrome() const {
    return monochrome.getValue();
}

bool
GeneralOptions::isVisualDebuggerEnabled() const {
#ifdef OPEN_GL_ENABLED
    return visualDebugger.getValue();
#else
    return false;
#endif
}

SceneAccelerationMethod
GeneralOptions::getSceneAcceleration() const {
    return static_cast<SceneAccelerationMethod>(sceneAcceleration.getValue());
}

RpkBackground *
GeneralOptions::createBackground() const {
    if ( !backgroundColor.hasValue() ) {
        return nullptr;
    }
    return new ConstantColorBackground(backgroundColor.getValue());
}

int
GeneralOptions::getThreads() const {
    return threads.getValue();
}

GeneralOptions::RadianceMethodChoice
GeneralOptions::getRadianceMethod() const {
    return static_cast<RadianceMethodChoice>(radianceMethodOption.getValue());
}

GeneralOptions::RaytracingMethodChoice
GeneralOptions::getRaytracingMethod() const {
#ifdef RAYTRACING_ENABLED
    return static_cast<RaytracingMethodChoice>(raytracingMethodOption.getValue());
#else
    return NO_RAYTRACING;
#endif
}

const char *
GeneralOptions::getRaytracerName() const {
    switch ( getRaytracingMethod() ) {
        case RAY_CASTING:
            return "RayCasting";
        case RAY_MATTING:
            return "RayMatting";
        case STOCHASTIC_RAYTRACING:
            return "StochasticRaytracing";
        case BIDIRECTIONAL_PATH_TRACING:
            return "BidirectionalPathTracing";
        default:
            return "none";
    }
}

const ChoiceOption &
GeneralOptions::getRadianceMethodOption() const {
    return radianceMethodOption;
}

#ifdef RAYTRACING_ENABLED
const ChoiceOption &
GeneralOptions::getRaytracingMethodOption() const {
    return raytracingMethodOption;
}
#endif
