#include "vsdk/toolkit/scene/SceneRadiometry.h"

SceneRadiometry::SceneRadiometry():
    totalArea(0.0),
    maxSelfEmittedRadiance(0.0, 0.0, 0.0),
    maxSelfEmittedPower(0.0, 0.0, 0.0),
    totalEmittedPower(0.0, 0.0, 0.0),
    estimatedAverageRadiance(0.0, 0.0, 0.0),
    averageReflectivity(0.0, 0.0, 0.0)
{
}

SceneRadiometry::SceneRadiometry(
    double inTotalArea,
    const ColorRgb &inMaxSelfEmittedRadiance,
    const ColorRgb &inMaxSelfEmittedPower,
    const ColorRgb &inTotalEmittedPower,
    const ColorRgb &inEstimatedAverageRadiance,
    const ColorRgb &inAverageReflectivity):
    totalArea(inTotalArea),
    maxSelfEmittedRadiance(inMaxSelfEmittedRadiance),
    maxSelfEmittedPower(inMaxSelfEmittedPower),
    totalEmittedPower(inTotalEmittedPower),
    estimatedAverageRadiance(inEstimatedAverageRadiance),
    averageReflectivity(inAverageReflectivity)
{
}
