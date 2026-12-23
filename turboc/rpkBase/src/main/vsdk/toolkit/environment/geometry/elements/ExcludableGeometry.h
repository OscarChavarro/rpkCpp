#ifndef __EXCLUDABLE_GEOMETRY__
#define __EXCLUDABLE_GEOMETRY__

/**
Identity of a geometry for a RayExclusionSet. Geometries of the patch hierarchy
(RpkGeometry) derive from it, so that an exclusion set, which lives at the
element level, can name the geometries it excludes without depending on the
patch hierarchy. It has no state: an excluded geometry is recognized only by its
address.
*/
class ExcludableGeometry {
  protected:
    ExcludableGeometry();
    ~ExcludableGeometry();
};

inline
ExcludableGeometry::ExcludableGeometry() {
}

inline
ExcludableGeometry::~ExcludableGeometry() {
}

#endif
