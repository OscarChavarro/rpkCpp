package vsdk.toolkit.scene;

import vsdk.toolkit.common.color.ColorRgb;

/**
Radiometric summary of the patches of a scene, computed once when the scene
is built (SceneBuilder) and read by the radiance methods and the tone
mapping: total surface area, largest self-emitted radiance and power, total
emitted power (background included), area-weighted average reflectivity and
the a-priori estimate of the average radiance in the scene.

Not counters: the solvers take refinement thresholds, ambient terms and
sample budgets from these values, so they change the images. Immutable
value, owned by the scene (Scene.getRadiometry).
*/
public final class SceneRadiometry {
    private final double totalArea;
    private final ColorRgb maxSelfEmittedRadiance;
    private final ColorRgb maxSelfEmittedPower;
    private final ColorRgb totalEmittedPower;
    private final ColorRgb estimatedAverageRadiance;
    private final ColorRgb averageReflectivity;

    /** The summary of an empty scene: all values zero */
    public SceneRadiometry() {
        this(
            0.0,
            new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(0.0, 0.0, 0.0),
            new ColorRgb(0.0, 0.0, 0.0));
    }

    public SceneRadiometry(
        double inTotalArea,
        ColorRgb inMaxSelfEmittedRadiance,
        ColorRgb inMaxSelfEmittedPower,
        ColorRgb inTotalEmittedPower,
        ColorRgb inEstimatedAverageRadiance,
        ColorRgb inAverageReflectivity)
    {
        totalArea = inTotalArea;
        maxSelfEmittedRadiance = inMaxSelfEmittedRadiance;
        maxSelfEmittedPower = inMaxSelfEmittedPower;
        totalEmittedPower = inTotalEmittedPower;
        estimatedAverageRadiance = inEstimatedAverageRadiance;
        averageReflectivity = inAverageReflectivity;
    }

    public double getTotalArea() {
        return totalArea;
    }

    public ColorRgb getMaxSelfEmittedRadiance() {
        return maxSelfEmittedRadiance;
    }

    public ColorRgb getMaxSelfEmittedPower() {
        return maxSelfEmittedPower;
    }

    public ColorRgb getTotalEmittedPower() {
        return totalEmittedPower;
    }

    public ColorRgb getEstimatedAverageRadiance() {
        return estimatedAverageRadiance;
    }

    public ColorRgb getAverageReflectivity() {
        return averageReflectivity;
    }
}
