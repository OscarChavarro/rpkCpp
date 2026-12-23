#ifndef __GENERAL_OPTIONS__
#define __GENERAL_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/scene/SceneAccelerationMethod.h"

class RpkBackground;

/**
The options that are not of one radiance or raytracing method: image size,
scene reading, the methods, threads and background
*/
class GeneralOptions : public CommandLineOptionGroup {
  public:
    /// Values of --radiance-method
    enum RadianceMethodChoice {
        GALERKIN = 0,
        STOCHASTIC_JACOBI = 1,
        RANDOM_WALK = 2,
        PHOTON_MAP = 3,
        DISCONTINUITY_MESHING = 4
    };

    /// Values of --raytracing-method
    enum RaytracingMethodChoice {
        NO_RAYTRACING = 0,
        RAY_CASTING = 1,
        RAY_MATTING = 2,
        STOCHASTIC_RAYTRACING = 3,
        BIDIRECTIONAL_PATH_TRACING = 4
    };

  private:
    static const CommandLineChoice RADIANCE_METHODS[];
    static const int RADIANCE_METHOD_COUNT;
    static const CommandLineChoice RAYTRACING_METHODS[];
    static const int RAYTRACING_METHOD_COUNT = 5;
    static const CommandLineChoice SCENE_ACCELERATIONS[];
    static const int SCENE_ACCELERATION_COUNT = 3;
    static const char *const THREADS_DESCRIPTION;

    IntegerOption width;
    IntegerOption height;
    IntegerOption lightQuarterCircleDivs;
    IntegerOption reflectorQuarterCircleDivs;
    FlagOption forceOneSided;
    FlagOption monochrome;
#ifdef OPEN_GL_ENABLED
    FlagOption visualDebugger;
#endif
    ChoiceOption sceneAcceleration;
    ColorRgbOption backgroundColor;
    IntegerOption threads;
    ChoiceOption radianceMethodOption;
#ifdef RAYTRACING_ENABLED
    ChoiceOption raytracingMethodOption;
#endif

  public:
    GeneralOptions();

    int getWidth() const;
    int getHeight() const;
    int getLightQuarterCircleDivs() const;
    int getReflectorQuarterCircleDivs() const;
    bool isForceOneSided() const;
    bool isMonochrome() const;
    bool isVisualDebuggerEnabled() const;
    SceneAccelerationMethod getSceneAcceleration() const;

    /**
    The background of --background-color, owned by the caller, or null
    without it
    */
    RpkBackground *createBackground() const;

    int getThreads() const;
    RadianceMethodChoice getRadianceMethod() const;
    RaytracingMethodChoice getRaytracingMethod() const;

    /**
    The name of the raytracer for `Raytrace::rayTraceCreate`
    ("none", "RayCasting", "RayMatting", "StochasticRaytracing",
    "BidirectionalPathTracing")
    */
    const char *getRaytracerName() const;

    const ChoiceOption &getRadianceMethodOption() const;
#ifdef RAYTRACING_ENABLED
    const ChoiceOption &getRaytracingMethodOption() const;
#endif
};

#endif
