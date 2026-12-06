package vsdk.toolkit.environment.geometry.elements;

/**
Identity of a geometry for a RayExclusionSet. Geometries of the skin level
(RpkGeometry) derive from it, so that an exclusion set, which lives at the
element level, can name the geometries it excludes without depending on the
skin level. It has no state: an excluded geometry is recognized only by its
reference.
*/
public abstract class ExcludableGeometry {
    protected ExcludableGeometry() {
    }
}
