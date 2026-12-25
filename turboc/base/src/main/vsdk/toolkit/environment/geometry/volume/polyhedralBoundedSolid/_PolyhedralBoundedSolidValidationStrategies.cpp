#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricCollapsedLaminaStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricPlanarityStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictFaceIntersectionsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_TopologicalIntegrityStrategy.h"

/**
Validates the basic incidence and cycle properties assumed by the half-edge
representation in [MANT1988].10.2.1 and [MANT1988].10.2.2.
*/
BOOLEAN _TopologicalIntegrityStrategy::validate(PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    (void)numericContext;
    // Validation only reads. A dangling pointer left by an operator is
    // reported; repairing it is PolyhedralBoundedSolidRepair's job, on
    // request (plan-stage11 Phase C).
    BOOLEAN backPointersOk = _PolyhedralBoundedSolidTopologicalValidator
        ::validateBackPointers(solidRef, msgRef);
    if ( !_PolyhedralBoundedSolidTopologicalValidator
        ::validateTopologicalIntegrity(solidRef) ) {
        if ( msgRef != 0 ) {
            *msgRef += "  - Topological integrity test failed.\n";
        }
        return FALSE;
    }
    return backPointersOk;
}

/**
Validates that each face can act as the planar polygon required by
[MANT1988].10.2.1 and can therefore support the face equation machinery of
[MANT1988].13.1.
*/
_GeometricPlanarityStrategy::_GeometricPlanarityStrategy(BOOLEAN inAcceptingFacesWithoutArea):
    acceptingFacesWithoutArea(inAcceptingFacesWithoutArea)
{
}

BOOLEAN _GeometricPlanarityStrategy::validate(PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    return PolyhedralBoundedSolidGeometricValidator
        ::validateAllFacesPlanarityAndPlanes(solidRef, numericContext, acceptingFacesWithoutArea, msgRef);
}

/**
Validates that loop boundaries behave as planar polygonal contours, in the
sense required by [MANT1988].10.2.1 for faces and by chapter [MANT1988].13
for geometric point-in-polygon style tests.
*/
BOOLEAN _GeometricStrictLoopsStrategy::validate(PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    return PolyhedralBoundedSolidGeometricValidator
        ::validateLoopsStrict(solidRef, numericContext, msgRef);
}

/**
Validates that distinct faces only meet in the ways allowed by
[MANT1988].15.2, criterion 3, relying on the geometric tests discussed in
chapter [MANT1988].13.
*/
BOOLEAN _GeometricStrictFaceIntersectionsStrategy::validate(PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    return PolyhedralBoundedSolidGeometricValidator
        ::validateFaceIntersectionsStrict(solidRef, numericContext, msgRef);
}

/**
Rejects collapsed laminae: two-face shells whose area is below
`PolyhedralBoundedSolidGeometricValidator::collapsedFaceAreaThreshold`.
*/
BOOLEAN _GeometricCollapsedLaminaStrategy::validate(PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    return PolyhedralBoundedSolidGeometricValidator
        ::validateNoCollapsedLaminae(solidRef, numericContext, msgRef);
}
