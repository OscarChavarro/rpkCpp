#ifndef __GEOMETRIC_PLANARITY_STRATEGY__
#define __GEOMETRIC_PLANARITY_STRATEGY__

#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidValidationStrategy.h"

/**
Applies the planar-face consistency expected from the half-edge face model in
[MANT1988].10.2.1 and from the face-equation discussion of [MANT1988].13.1.
*/
class _GeometricPlanarityStrategy : public _PolyhedralBoundedSolidValidationStrategy {
private:
    bool acceptingFacesWithoutArea;

public:
    /// @param inAcceptingFacesWithoutArea true to let faces without area go without a plane
    explicit _GeometricPlanarityStrategy(bool inAcceptingFacesWithoutArea);

    virtual bool validate(PolyhedralBoundedSolid* solid,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
        java::String* msg) override;
};

#endif
