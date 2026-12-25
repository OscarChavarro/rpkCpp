#ifndef __PBS_VALIDATION_ENGINE__
#define __PBS_VALIDATION_ENGINE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/atomic/AtomicLong.h"

#include "java/lang/String.h"
#include "java/lang/IllegalArgumentException.h"
class PolyhedralBoundedSolid;

/**
Orchestrates validation passes that preserve the half-edge representation of
[MANT1988].10 and the geometric consistency conditions used by chapters
[MANT1988].13 and [MANT1988].15.
*/
class PolyhedralBoundedSolidValidationEngine {
public:
    /**
    Runs a lightweight validation pass aimed at intermediate models that still
    need to respect the face/loop/half-edge structure of [MANT1988].10.2.1 and
    the planar-face assumptions of [MANT1988].13.1.
    @param solidRef solid to validate; its validation state is updated
    @param acceptingFacesWithoutArea true to accept faces whose area is
    below `PolyhedralBoundedSolidGeometricValidator::collapsedFaceAreaThreshold`
    without a containing plane: the faces of wires and of isolated vertices
    (`PolylineSet`, `PointCloud`), as viewers and editors such as
    SceneEditorApplication and PolyhedralBoundedSolidExample show them.
    False where the solid must be a planar-faced model, as for the set
    operations, the splitter, the constructions and the STL and STEP files
    @return true when the solid is valid
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN validateIntermediate(PolyhedralBoundedSolid* solidRef, BOOLEAN acceptingFacesWithoutArea);

    /**
    Validates both operands of a boolean operation before the pipeline
    starts: validateIntermediate on each solid, no coincident vertices, and
    unique face and vertex ids. It only reads.
    @param solidARef first operand
    @param solidBRef second operand
    @param msgRef receives failure details, can be null
    @return true only when both solids pass all checks
    */
    /// BORROW: `solidARef`, `solidBRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateBooleanInputs(PolyhedralBoundedSolid* solidARef,
        PolyhedralBoundedSolid* solidBRef, String* msgRef);

    /**
    Runs a stricter validation pass that additionally enforces the non-self-
    intersection expectations stated for valid boundary models in
    [MANT1988].15.2.
    @param solidRef solid to validate; its validation state is updated
    @return true when the solid is valid
    */
    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static BOOLEAN validateStrict(PolyhedralBoundedSolid* solidRef);

    /**
    Runs strict validation and appends actionable failure detail to `msgRef`.
    @param solidRef solid to validate; its validation state is updated
    @param msgRef receives failure details, can be null
    @return true when the solid is valid
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateStrict(PolyhedralBoundedSolid* solidRef, String* msgRef);

    /**
    @return number of strict validation invocations, a diagnostic counter
    */
    static long getStrictValidationInvocationCount();

    /**
    Resets the strict-validation diagnostic counter.
    */
    static void resetStrictValidationInvocationCount();

    /**
    Decides whether two solids represent the same geometric set within
    tolerance: same cardinality of vertices, edges and faces, same bounding
    box and a pairwise vertex position coincidence. Used by setOp to detect
    the degenerate case `A op A_clone`.
    @param aRef first operand
    @param bRef second operand
    @param tolerance vertex coincidence epsilon
    @return true if the two solids are interchangeable as boolean operands
    */
    /// BORROW: `aRef`, `bRef`: valid during the call; never deleted here.
    static BOOLEAN areGeometricallyIdentical(PolyhedralBoundedSolid* aRef,
        PolyhedralBoundedSolid* bRef, double tolerance);

private:
    static AtomicLong strictValidationInvocationCount;
    /// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
    static BOOLEAN validateBooleanInput(const String& name,
        PolyhedralBoundedSolid* solidRef, String* msgRef);
    PolyhedralBoundedSolidValidationEngine();
};

#endif
