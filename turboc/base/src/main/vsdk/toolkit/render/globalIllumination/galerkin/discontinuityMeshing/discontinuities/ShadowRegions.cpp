#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PlanarClipping.h"

ShadowRegions::ShadowRegions():
    classified(FALSE),
    umbra(NULL),
    penumbra(NULL)
{
}

ShadowRegions::ShadowRegions(Polygon2D *inUmbra, Polygon2D *inPenumbra):
    classified(TRUE),
    umbra(inUmbra),
    penumbra(inPenumbra)
{
}

ShadowRegions::~ShadowRegions() {
    delete umbra;
    delete penumbra;
}

BOOLEAN
ShadowRegions::isClassified() const {
    return classified;
}

const Polygon2D *
ShadowRegions::getUmbra() const {
    return umbra;
}

const Polygon2D *
ShadowRegions::getPenumbra() const {
    return penumbra;
}

ShadowRegions::Visibility
ShadowRegions::classify(const Vector2Dd &point, double tolerance) const {
    if ( !classified ) {
        return PARTIAL;
    }
    const int inUmbra = PlanarClipping::classifyPoint(*umbra, point, tolerance);
    if ( inUmbra > 0 ) {
        return OCCLUDED;
    }
    if ( inUmbra == 0 ) {
        return PARTIAL;
    }
    return PlanarClipping::classifyPoint(*penumbra, point, tolerance) < 0 ? VISIBLE : PARTIAL;
}
