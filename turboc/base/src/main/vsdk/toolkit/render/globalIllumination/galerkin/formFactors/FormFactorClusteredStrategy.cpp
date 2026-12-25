#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/formFactors/FormFactorClusteredStrategy.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShadowCache.h"

const double FormFactorClusteredStrategy::KERNEL_BOUND_START = 1e30;

/**
Like above, but with a constant approximation on both the receiver and source
element, which makes things slightly simpler
*/
void
FormFactorClusteredStrategy::doConstantAreaToAreaFormFactor(
    Interaction *linkRef,
    const CubatureRule *cubatureRuleRcvRef,
    const CubatureRule *cubatureRuleSrcRef,
    double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    /// BORROW: result of `Interaction::getReceiverElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *receiverElementRef = linkRef->getReceiverElement();
    /// BORROW: result of `Interaction::getSourceElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *sourceElementRef = linkRef->getSourceElement();
    double Gx;
    double G = 0.0;
    double gMin = KERNEL_BOUND_START;
    double gMax = -KERNEL_BOUND_START;

    for ( int k = 0; k < cubatureRuleRcvRef->getNumberOfNodes(); k++ ) {
        Gx = 0.0;
        for ( int l = 0; l < cubatureRuleSrcRef->getNumberOfNodes(); l++ ) {
            Gx += cubatureRuleSrcRef->getWeight(l) * GxyRef[k][l];
        }
        Gx *= sourceElementRef->getArea();

        G += cubatureRuleRcvRef->getWeight(k) * Gx;

        if ( Gx > gMax ) {
            gMax = Gx;
        }
        if ( Gx < gMin ) {
            gMin = Gx;
        }
    }
    // The constant cluster kernel (0.25 cosine terms, cubature nodes on bounding box
    // corners) can produce a form factor G = K / receiverArea far above 1 for nearly
    // touching clusters (e.g. the office3 bookshelf boards, ~1 cm apart): sample node
    // pairs almost coincide and 1/(PI*d^2) explodes. Reciprocal links with G > 1 form a
    // feedback loop with gain above 1 that makes the radiosity solution diverge (red
    // glow on the shelf). Energy conservation bounds any real form factor by 1, so the
    // estimate is clamped here; legitimate links always satisfy G < 1 and are unaffected.
    if ( G > 1.0 ) {
        G = 1.0;
    }

    linkRef->getK()[0] = ((double)(receiverElementRef->getArea() * G));

    linkRef->setDeltaK(((double)(G - gMin)));
    if ( gMax - G > linkRef->getDeltaK() ) {
        linkRef->setDeltaK(((double)(gMax - G)));
    }

    linkRef->setNumORecvCbtrPstns(1);
}

/**
Return a floating point number in the range [0..1].
0 indicates that there is
full occlusion, 1 that there is full visibility and a number in between
that there is visibility with at least one occluder with feature size
smaller than the specified minimum feature size. (Such occluders have been
replaced by a box containing an isotropic participating medium with
suitable extinction properties.) rcvdist is the distance from the origin of
the ray (assumed to be on the source) to the receiver surface. srcsize
is the diameter of the source surface. min feature size is the minimal
diameter of a feature (umbra or whole lit region on the receiver)
that one is interested in. Approximate visibility computations are allowed
for occluders that cast features with diameter smaller than
min feature size. If there is a "hard" occlusion, the first patch tested that
lead to this conclusion is added to the shadow cache
*/
double
FormFactorClusteredStrategy::geomListMultiResVis(
    const GalerkinCandidateList *geometryOccluderListRef,
    ShadowCache *shadowCacheRef,
    Ray *rayRef,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const GalerkinState *galerkinStateRef,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    double vis = 1.0;

    for ( int i = 0; geometryOccluderListRef != NULL && i < geometryOccluderListRef->size(); i++ ) {
        double v = FormFactorClusteredStrategy::occluderMultiResVis(
            shadowCacheRef, geometryOccluderListRef->getNode(i), geometryOccluderListRef, i,
            rayRef, rcvDist, srcSize, minimumFeatureSize, galerkinStateRef, exclusions, epsilon);
        if ( v < epsilon ) {
            return 0.0;
        } else {
            vis *= v;
        }
    }

    return vis;
}

double
FormFactorClusteredStrategy::occluderMultiResVis(
    ShadowCache *shadowCacheRef,
    const int node,
    const GalerkinCandidateList *candidatesRef,
    const int entry,
    Ray *rayRef,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const GalerkinState *galerkinStateRef,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    /// BORROW: result of `GalerkinState::getGeometries`; valid in this function; never deleted
    /// here.
    const GalerkinGeometryTable *geometriesRef = galerkinStateRef->getGeometries();
    if ( exclusions.excludesNode(node) ) {
        return 1.0;
    }

    // A face set made by shaft culling is bounded and has no cluster element
    if ( node >= 0 && !geometriesRef->isBounded(node) ) {
        Logger::reportMessage("FormFactorClusteredStrategy", Logger::FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
    }

    double fSize = Double::MAX_VALUE;
    double tMinimum = rcvDist * epsilon;
    double tMaximum = rcvDist;
    /// BORROW: `getBounds`; valid in this function; never deleted here.
    const AxisAlignedBoundingBox *boundingBoxRef = node >= 0 ? &geometriesRef->getBounds(node) : &candidatesRef->getBounds(entry);

    // Check ray/bounding volume intersection and compute feature size of occluder
    Vector3Dd vectorTmp;
    /// BORROW: result of `GalerkinState::clusterElement`; valid in this function; never deleted
    /// here.
    const GalerkinElement *clusterRef = galerkinStateRef->clusterElement(node);

    vectorTmp = rayRef->getOrigin().add(rayRef->getDirection().multiply(((double)(tMinimum))));
    if ( !boundingBoxRef->containsPointWithTolerance(vectorTmp, 0.0) ) {
        if ( !boundingBoxRef->clipRaySegment(*rayRef, &tMinimum, &tMaximum, epsilon) ) {
            // Ray doesn't intersect the bounding box of the occluder within
            // distance interval tMinimum ... tMaximum
            return 1.0;
        }

        if ( clusterRef ) {
            // Compute feature size using equivalent blocker size of the occluder
            double t = (tMinimum + tMaximum) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
            fSize = srcSize + rcvDist / t * (clusterRef->getBlockerSize() - srcSize);
        }
    }

    if ( fSize < minimumFeatureSize ) {
        double kappa = 0.0;

        double vol =
                (boundingBoxRef->extent(0) + epsilon) *
                (boundingBoxRef->extent(1) + epsilon) *
                (boundingBoxRef->extent(2) + epsilon);

        if ( clusterRef != NULL ) {
            kappa = clusterRef->getArea() / (4.0 * vol);
        }
        return Math::exp(-kappa * (tMaximum - tMinimum));
    } else {
        if ( node >= 0 && geometriesRef->isAggregate(node) ) {
            double vis = 1.0;
            for ( int i = 0; i < geometriesRef->getNumberOfItems(node); i++ ) {
                double v = FormFactorClusteredStrategy::occluderMultiResVis(
                    shadowCacheRef, geometriesRef->getItem(node, i), NULL, -1,
                    rayRef, rcvDist, srcSize, minimumFeatureSize, galerkinStateRef, exclusions, epsilon);
                if ( v < epsilon ) {
                    return 0.0;
                } else {
                    vis *= v;
                }
            }
            return vis;
        } else {
            const GalerkinFaceTable &faces = *galerkinStateRef->getFaces();
            const int hit = node >= 0
                ? GalerkinOccluderTest::nodeFacesFirstHit(faces, *geometriesRef, node, rayRef, rcvDist * epsilon, &rcvDist, exclusions)
                : GalerkinOccluderTest::faceSetFirstHit(faces, *candidatesRef, entry, rayRef, rcvDist * epsilon, &rcvDist, exclusions);

            if ( hit >= 0 ) {
                shadowCacheRef->addToShadowCache(hit);
                return 0.0;
            } else {
                return 1.0;
            }
        }
    }
}
