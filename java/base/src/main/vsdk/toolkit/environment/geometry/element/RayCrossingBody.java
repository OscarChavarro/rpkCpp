package vsdk.toolkit.environment.geometry.element;

import vsdk.toolkit.environment.geometry.Geometry;

/**
The body a ray crossing is attributed to: the scene's solid that places the
crossed geometry (`vsdk.toolkit.environment.scene.SceneSolid` implements it).
The geometry layer carries the attribution through this interface, so it does
not depend on the scene.
*/
public interface RayCrossingBody {
    /**
    @return the geometry of the body
    */
    Geometry getGeometry();
}
