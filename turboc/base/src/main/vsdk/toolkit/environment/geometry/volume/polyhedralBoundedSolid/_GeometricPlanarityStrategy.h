#ifndef __GMTRC_PLNRTY_STRTGY__
#define __GMTRC_PLNRTY_STRTGY__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidValidationStrategy.h"

/**
Applies the planar-face consistency expected from the half-edge face model in
[MANT1988].10.2.1 and from the face-equation discussion of [MANT1988].13.1.
*/
class _GeometricPlanarityStrategy : public _PolyhedralBoundedSolidValidationStrategy {
private:
    BOOLEAN acceptingFacesWithoutArea;

public:
    /// @param inAcceptingFacesWithoutArea true to let faces without area go without a plane
    explicit _GeometricPlanarityStrategy(BOOLEAN inAcceptingFacesWithoutArea);

    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    virtual BOOLEAN validate(PolyhedralBoundedSolid* solidRef,
        const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
        String* msgRef);
};

#endif
