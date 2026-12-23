#ifndef __SHADOW_REGIONS__
#define __SHADOW_REGIONS__

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"

/**
The umbra and the penumbra of one source polygon on one patch, in the frame
of the patch and clipped to it (doc/discontinuityMeshing.md, step 3 of the
location). Outside both, the whole source is visible. An unclassified pair
(a Weiler-Atherton clip was abandoned) has no regions: its elements are
always partially visible. Owns its polygons. Immutable once built.
*/
class ShadowRegions {
  public:
    /** The visibility of the source from a point or a region of the patch */
    enum Visibility {
        VISIBLE = 0,
        PARTIAL = 1,
        OCCLUDED = 2
    };

  private:
    BOOLEAN classified;
    Polygon2D *umbra; // Owned, null when unclassified
    Polygon2D *penumbra; // Owned, null when unclassified

    // Not copyable: declared, not defined
    ShadowRegions(const ShadowRegions &);
    ShadowRegions &operator=(const ShadowRegions &);

  public:
    /** Unclassified regions */
    ShadowRegions();

    /** Takes the polygons */
    ShadowRegions(Polygon2D *inUmbra, Polygon2D *inPenumbra);
    ~ShadowRegions();

    BOOLEAN isClassified() const;
    const Polygon2D *getUmbra() const;
    const Polygon2D *getPenumbra() const;

    /** The visibility at a point of the frame of the patch: PARTIAL also on a region boundary */
    Visibility classify(const Vector2Dd &point, double tolerance) const;
};

#endif
