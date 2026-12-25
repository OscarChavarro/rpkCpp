#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricCollapsedLaminaStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricPlanarityStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictFaceIntersectionsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_TopologicalIntegrityStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/lang/IllegalArgumentException.h"

AtomicLong PolyhedralBoundedSolidValidationEngine::strictValidationInvocationCount(0L);


/// BORROW: string constant; never deleted.
static const char* const CLASS_NAME = "PolyhedralBoundedSolidValidationEngine";

/**
Runs the strategies in order, stopping at the first failure.
@return true when all strategies succeed
*/
/// BORROW: `solidRef`, `msgRef`: valid during the call; never deleted here.
static BOOLEAN runStrategies(
    ArrayList<_PolyhedralBoundedSolidValidationStrategy*>& strategies,
    PolyhedralBoundedSolid* solidRef,
    const PolyhedralBoundedSolidNumericPolicy::ToleranceContext& numericContext,
    String* msgRef)
{
    BOOLEAN ok = TRUE;
    long i;

    for ( i = 0; i < strategies.size(); i++ ) {
        if ( !strategies.get(i)->validate(solidRef, numericContext, msgRef) ) {
            ok = FALSE;
            break;
        }
    }
    for ( i = 0; i < strategies.size(); i++ ) {
        delete strategies.get(i);
    }
    return ok;
}

/// BORROW: `msgRef`: valid during the call; never deleted here.
static void append(String* msgRef, const String& text)
{
    if ( msgRef != 0 ) {
        *msgRef += text;
    }
}


BOOLEAN PolyhedralBoundedSolidValidationEngine::validateIntermediate(
    PolyhedralBoundedSolid* solidRef,
    BOOLEAN acceptingFacesWithoutArea)
{
    String msg;
    BOOLEAN ok;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    ArrayList<_PolyhedralBoundedSolidValidationStrategy*> strategies;

    strategies.add(new _GeometricPlanarityStrategy(acceptingFacesWithoutArea));
    strategies.add(new _TopologicalIntegrityStrategy());
    ok = runStrategies(strategies, solidRef, numericContext, &msg);

    solidRef->setValidationState(ok);
    if ( !ok ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING,
            "validateIntermediate",
            String("Solid validation test failed!:\n") + msg);
    }
    return ok;
}

/**
Validates both operands of a boolean operation before the pipeline
starts: validateIntermediate on each solid, no coincident vertices, and
unique face and vertex ids. Returns true only when both solids pass all
checks; the reasons go to `msgRef`.

<p>It only reads. Until plan-stage11 Phase C it welded the coincident
vertices it found and validated again, so validating could change the
operands. The set operator now prepares its own copies of the operands
before calling this (see
{@link PolyhedralBoundedSolidTopologyEditing#weldCoincidentVertices}).</p>
*/
BOOLEAN PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(
    PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef,
    String* msgRef)
{
    BOOLEAN ok = TRUE;

    if ( !validateIntermediate(solidARef, FALSE) ) {
        append(msgRef, "solidA failed validateIntermediate\n");
        ok = FALSE;
    }
    if ( !validateIntermediate(solidBRef, FALSE) ) {
        append(msgRef, "solidB failed validateIntermediate\n");
        ok = FALSE;
    }
    if ( !ok ) {
        return FALSE;
    }
    ok &= validateBooleanInput("solidA", solidARef, msgRef);
    ok &= validateBooleanInput("solidB", solidBRef, msgRef);
    return ok;
}

BOOLEAN PolyhedralBoundedSolidValidationEngine::validateBooleanInput(
    const String& name, PolyhedralBoundedSolid* solidRef, String* msgRef)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    String sub;
    BOOLEAN ok = TRUE;

    if ( !PolyhedralBoundedSolidGeometricValidator
            ::validateNoCoincidentVertices(solidRef, context, &sub) ) {
        append(msgRef, name + " has coincident vertices:\n" + sub);
        ok = FALSE;
    }
    sub = "";
    if ( !PolyhedralBoundedSolidGeometricValidator
            ::validateUniqueFaceAndVertexIds(solidRef, &sub) ) {
        append(msgRef, name + " has ID violations:\n" + sub);
        ok = FALSE;
    }
    return ok;
}

BOOLEAN PolyhedralBoundedSolidValidationEngine::validateStrict(PolyhedralBoundedSolid* solidRef)
{
    String msg;
    return validateStrict(solidRef, &msg);
}

BOOLEAN PolyhedralBoundedSolidValidationEngine::validateStrict(
    PolyhedralBoundedSolid* solidRef,
    String* msgRef)
{
    String localMsg;
    BOOLEAN ok;

    if ( msgRef == 0 ) {
        msgRef = &localMsg;
    }
    strictValidationInvocationCount.incrementAndGet();

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    ArrayList<_PolyhedralBoundedSolidValidationStrategy*> strategies;

    strategies.add(new _GeometricPlanarityStrategy(FALSE));
    strategies.add(new _TopologicalIntegrityStrategy());
    strategies.add(new _GeometricStrictLoopsStrategy());
    strategies.add(new _GeometricCollapsedLaminaStrategy());
    strategies.add(new _GeometricStrictFaceIntersectionsStrategy());
    ok = runStrategies(strategies, solidRef, numericContext, msgRef);

    if ( ok ) {
        PolyhedralBoundedSolidTopologySummary topology =
            PolyhedralBoundedSolidTopologySummary::from(solidRef);
        if ( topology.hasUniversalContradiction() ) {
            *msgRef += String("  - Global topology contradiction: ") +
                topology.toString() + "\n";
            ok = FALSE;
        }
    }

    solidRef->setValidationState(ok);
    if ( !ok ) {
        Logger::reportMessage(CLASS_NAME, Logger::WARNING, "validateStrict",
            String("Solid validation test failed!:\n") + *msgRef);
    }
    return ok;
}

long PolyhedralBoundedSolidValidationEngine::getStrictValidationInvocationCount()
{
    return strictValidationInvocationCount.get();
}

void PolyhedralBoundedSolidValidationEngine::resetStrictValidationInvocationCount()
{
    strictValidationInvocationCount.set(0L);
}

BOOLEAN PolyhedralBoundedSolidValidationEngine::areGeometricallyIdentical(
    PolyhedralBoundedSolid* aRef,
    PolyhedralBoundedSolid* bRef,
    double tolerance)
{
    if ( aRef == 0 || bRef == 0 ) {
        return FALSE;
    }
    if ( aRef->getVerticesList().size() != bRef->getVerticesList().size() ) {
        return FALSE;
    }
    if ( aRef->getEdgesList().size() != bRef->getEdgesList().size() ) {
        return FALSE;
    }
    if ( aRef->getPolygonsList().size() != bRef->getPolygonsList().size() ) {
        return FALSE;
    }
    /// OWN: deleted in this function.
    double* ma = aRef->getMinMax();
    /// OWN: deleted in this function.
    double* mb = bRef->getMinMax();
    BOOLEAN sameBox = TRUE;
    long i;
    for ( i = 0; i < 6; i++ ) {
        if ( fabs(ma[i] - mb[i]) > tolerance ) {
            sameBox = FALSE;
            break;
        }
    }
    delete[] ma;
    delete[] mb;
    if ( !sameBox ) {
        return FALSE;
    }

    // Pairwise vertex coincidence: every vertex in A has at least
    // one matching counterpart in B (and by cardinality this implies
    // a bijection). O(n^2) on vertex count.
    long int n = aRef->getVerticesList().size();
    ArrayList<BOOLEAN> matched(Collections<BOOLEAN>::nCopies(n, FALSE));
    for ( i = 0; i < n; i++ ) {
        Vector3Dd pa = aRef->getVerticesList().get(i)->getPosition();
        BOOLEAN found = FALSE;
        for ( long int j = 0; j < n; j++ ) {
            if ( matched.get(j) ) continue;
            Vector3Dd pb = bRef->getVerticesList().get(j)->getPosition();
            if ( fabs(pa.x() - pb.x()) <= tolerance
                 && fabs(pa.y() - pb.y()) <= tolerance
                 && fabs(pa.z() - pb.z()) <= tolerance ) {
                matched.get(j) = TRUE;
                found = TRUE;
                break;
            }
        }
        if ( !found ) return FALSE;
    }
    return TRUE;
}
