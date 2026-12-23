/**
Identity of a geometry for a RayExclusionSet. Geometries of the patch hierarchy
(Geometry) derive from it, so that an exclusion set, which lives at the
element level, can name the geometries it excludes without depending on the
patch hierarchy. It has no state: an excluded geometry is recognized only by its
reference.
*/
export abstract class ExcludableGeometry {
  protected constructor() {
  }
}
