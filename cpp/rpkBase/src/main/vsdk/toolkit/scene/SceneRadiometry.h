#ifndef __SCENE_RADIOMETRY__
#define __SCENE_RADIOMETRY__

#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Radiometric summary of the patches of a scene, computed once when the scene
is built (SceneBuilder) and read by the radiance methods and the tone
mapping: total surface area, largest self-emitted radiance and power, total
emitted power (background included), area-weighted average reflectivity and
the a-priori estimate of the average radiance in the scene.

Not counters: the solvers take refinement thresholds, ambient terms and
sample budgets from these values, so they change the images. Immutable
value, owned by the scene (Scene::getRadiometry).
*/
class SceneRadiometry final {
  private:
    double totalArea;
    ColorRgb maxSelfEmittedRadiance;
    ColorRgb maxSelfEmittedPower;
    ColorRgb totalEmittedPower;
    ColorRgb estimatedAverageRadiance;
    ColorRgb averageReflectivity;

  public:
    /** The summary of an empty scene: all values zero */
    SceneRadiometry();
    SceneRadiometry(
        double inTotalArea,
        const ColorRgb &inMaxSelfEmittedRadiance,
        const ColorRgb &inMaxSelfEmittedPower,
        const ColorRgb &inTotalEmittedPower,
        const ColorRgb &inEstimatedAverageRadiance,
        const ColorRgb &inAverageReflectivity);

    inline double getTotalArea() const;
    inline const ColorRgb &getMaxSelfEmittedRadiance() const;
    inline const ColorRgb &getMaxSelfEmittedPower() const;
    inline const ColorRgb &getTotalEmittedPower() const;
    inline const ColorRgb &getEstimatedAverageRadiance() const;
    inline const ColorRgb &getAverageReflectivity() const;
};

inline double
SceneRadiometry::getTotalArea() const {
    return totalArea;
}

inline const ColorRgb &
SceneRadiometry::getMaxSelfEmittedRadiance() const {
    return maxSelfEmittedRadiance;
}

inline const ColorRgb &
SceneRadiometry::getMaxSelfEmittedPower() const {
    return maxSelfEmittedPower;
}

inline const ColorRgb &
SceneRadiometry::getTotalEmittedPower() const {
    return totalEmittedPower;
}

inline const ColorRgb &
SceneRadiometry::getEstimatedAverageRadiance() const {
    return estimatedAverageRadiance;
}

inline const ColorRgb &
SceneRadiometry::getAverageReflectivity() const {
    return averageReflectivity;
}

#endif
