#include "vsdk/toolkit/scene/builder/ConstantColorBackground.h"
#include "app/options/GeneralOptions.h"

#ifdef RAYTRACING_ENABLED
const CommandLineChoice GeneralOptions::RADIANCE_METHODS[] = {
    CommandLineChoice("galerkin", GALERKIN, "Galerkin radiosity"),
    CommandLineChoice("discontinuity-meshing", DISCONTINUITY_MESHING, "Hierarchical radiosity with discontinuity meshing"),
    CommandLineChoice("stochastic-jacobi", STOCHASTIC_JACOBI, "Stochastic Jacobi radiosity"),
    CommandLineChoice("random-walk", RANDOM_WALK, "Random walk radiosity"),
    CommandLineChoice("photon-map", PHOTON_MAP, "Photon map")
};
const int GeneralOptions::RADIANCE_METHOD_COUNT = 5;
#else
const CommandLineChoice GeneralOptions::RADIANCE_METHODS[] = {
    CommandLineChoice("galerkin", GALERKIN, "Galerkin radiosity"),
    CommandLineChoice("discontinuity-meshing", DISCONTINUITY_MESHING, "Hierarchical radiosity with discontinuity meshing")
};
const int GeneralOptions::RADIANCE_METHOD_COUNT = 2;
#endif

// The names in the second column of the comments are the ones of Raytrace::rayTraceCreate
const CommandLineChoice GeneralOptions::RAYTRACING_METHODS[] = {
    CommandLineChoice("none", NO_RAYTRACING, "No pixel-based radiance computation"),
    CommandLineChoice("ray-casting", RAY_CASTING, "Ray casting of the radiance solution"),
    CommandLineChoice("ray-matting", RAY_MATTING, "Ray matting"),
    CommandLineChoice("stochastic-raytracing", STOCHASTIC_RAYTRACING, "Stochastic raytracing and final gathers"),
    CommandLineChoice("bidirectional-path-tracing", BIDIRECTIONAL_PATH_TRACING, "Bidirectional path tracing")
};

const CommandLineChoice GeneralOptions::SCENE_ACCELERATIONS[] = {
    CommandLineChoice("wald2007", WALD2007_ACCELERATION, "Binned SAH bounding volume hierarchy"),
    CommandLineChoice("voxel", VOXEL_ACCELERATION, "RenderPark's voxel grid"),
    CommandLineChoice("bruteforce", BRUTE_FORCE_ACCELERATION, "No spatial index: every patch is tested"),
    CommandLineChoice("legacy", LEGACY_VOXEL_ACCELERATION, "RenderPark's original voxel grid, kept for comparison")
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
    sceneAcceleration("scene-acceleration", "METHOD", "Spatial index of the ray queries against the scene.",
        SCENE_ACCELERATIONS, SCENE_ACCELERATION_COUNT, WALD2007_ACCELERATION),
    backgroundColor("background-color", "R G B", "Color of a uniform background; without it there is no "
        "background."),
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
    radianceMethodOption.setRequired();
    addOption(width);
    addOption(height);
    addOption(lightQuarterCircleDivs);
    addOption(reflectorQuarterCircleDivs);
    addOption(forceOneSided);
    addOption(monochrome);
    addOption(sceneAcceleration);
    addOption(backgroundColor);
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

SceneAccelerationMethod
GeneralOptions::getSceneAcceleration() const {
    return (SceneAccelerationMethod)(sceneAcceleration.getValue());
}

RpkBackground *
GeneralOptions::createBackground() const {
    if ( !backgroundColor.hasValue() ) {
        return NULL;
    }
    return new ConstantColorBackground(backgroundColor.getValue());
}

GeneralOptions::RadianceMethodChoice
GeneralOptions::getRadianceMethod() const {
    return (RadianceMethodChoice)(radianceMethodOption.getValue());
}

GeneralOptions::RaytracingMethodChoice
GeneralOptions::getRaytracingMethod() const {
#ifdef RAYTRACING_ENABLED
    return (RaytracingMethodChoice)(raytracingMethodOption.getValue());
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
