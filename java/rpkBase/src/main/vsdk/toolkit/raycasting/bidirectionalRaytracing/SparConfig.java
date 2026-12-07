package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.scene.RadianceMethod;

// Spar Config stores handy config params
public class SparConfig {
    public BidirectionalPathRaytracerConfig baseConfig;

    // Needed in weighted multi-pass methods
    public Spar leSpar;
    public Spar ldSpar;

    // Needed to read out the radiance stored by the radiance method
    public RadianceMethod radianceMethod;
    public CameraRaySampler camera;
    public boolean smoothShading;
    public double epsilon;
}
