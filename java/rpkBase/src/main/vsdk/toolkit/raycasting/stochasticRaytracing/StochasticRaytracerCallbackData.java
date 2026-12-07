package vsdk.toolkit.raycasting.stochasticRaytracing;

import vsdk.toolkit.scene.RadianceMethod;

public class StochasticRaytracerCallbackData {
    public final StochasticRaytracingConfiguration config;
    public final RadianceMethod radianceMethod;
    public final boolean smoothShading;

    public StochasticRaytracerCallbackData(StochasticRaytracingConfiguration config,
                                           RadianceMethod radianceMethod, boolean smoothShading) {
        this.config = config;
        this.radianceMethod = radianceMethod;
        this.smoothShading = smoothShading;
    }
}
