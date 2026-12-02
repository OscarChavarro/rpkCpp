package vsdk.toolkit.common.statistics;

import vsdk.toolkit.common.color.ColorRgb;

public class RadianceStatistics {
    public double totalArea;
    public ColorRgb maxSelfEmittedRadiance;
    public ColorRgb maxSelfEmittedPower;
    public ColorRgb totalEmittedPower;
    public ColorRgb estimatedAverageRadiance;
    public ColorRgb averageReflectivity;

    public RadianceStatistics() {
        totalArea = 0.0;
        maxSelfEmittedRadiance = new ColorRgb();
        maxSelfEmittedPower = new ColorRgb();
        totalEmittedPower = new ColorRgb();
        estimatedAverageRadiance = new ColorRgb();
        averageReflectivity = new ColorRgb();
    }

    public void reset() {
        totalArea = 0.0;
        maxSelfEmittedRadiance = new ColorRgb();
        maxSelfEmittedPower = new ColorRgb();
        totalEmittedPower = new ColorRgb();
        estimatedAverageRadiance = new ColorRgb();
        averageReflectivity = new ColorRgb();
    }
}
