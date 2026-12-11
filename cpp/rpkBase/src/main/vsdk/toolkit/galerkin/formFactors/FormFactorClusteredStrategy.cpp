#include "java/lang/Double.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/formFactors/FormFactorClusteredStrategy.h"
#include "vsdk/toolkit/galerkin/shaftCulling/ShadowCache.h"

/**
Like above, but with a constant approximation on both the receiver and source
element, which makes things slightly simpler
*/
void
FormFactorClusteredStrategy::doConstantAreaToAreaFormFactor(
    Interaction *link,
    const CubatureRule *cubatureRuleRcv,
    const CubatureRule *cubatureRuleSrc,
    double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    const GalerkinElement *receiverElement = link->getReceiverElement();
    const GalerkinElement *sourceElement = link->getSourceElement();
    double Gx;
    double G = 0.0;
    double gMin = Numeric::HUGE_DOUBLE_VALUE;
    double gMax = -Numeric::HUGE_DOUBLE_VALUE;

    for ( int k = 0; k < cubatureRuleRcv->getNumberOfNodes(); k++ ) {
        Gx = 0.0;
        for ( int l = 0; l < cubatureRuleSrc->getNumberOfNodes(); l++ ) {
            Gx += cubatureRuleSrc->getWeight(l) * Gxy[k][l];
        }
        Gx *= sourceElement->getArea();

        G += cubatureRuleRcv->getWeight(k) * Gx;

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

    link->getK()[0] = static_cast<double>(receiverElement->getArea() * G);

    link->setDeltaK(static_cast<double>(G - gMin));
    if ( gMax - G > link->getDeltaK() ) {
        link->setDeltaK(static_cast<double>(gMax - G));
    }

    link->setNumberOfReceiverCubaturePositions(1);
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
FormFactorClusteredStrategy::geomListMultiResolutionVisibility(
    const java::ArrayList<RpkGeometry *> *geometryOccluderList,
    ShadowCache *shadowCache,
    Ray *ray,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const RayExclusionSet &exclusions,
    double epsilon)
{
    double vis = 1.0;

    for ( int i = 0; geometryOccluderList != nullptr && i < geometryOccluderList->size(); i++ ) {
        double v = FormFactorClusteredStrategy::geometryMultiResolutionVisibility(
            shadowCache, geometryOccluderList->get(i), ray, rcvDist, srcSize, minimumFeatureSize, exclusions, epsilon);
        if ( v < epsilon ) {
            return 0.0;
        } else {
            vis *= v;
        }
    }

    return vis;
}

double
FormFactorClusteredStrategy::geometryMultiResolutionVisibility(
    ShadowCache *shadowCache,
    RpkGeometry *geometry,
    Ray *ray,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const RayExclusionSet &exclusions,
    double epsilon)
{
    if ( exclusions.excludesGeometry(geometry) ) {
        return 1.0;
    }

    if ( !geometry->bounded ) {
        Logger::reportMessage("FormFactorClusteredStrategy", Logger::FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
    }

    double fSize = java::Double::MAX_VALUE;
    double tMinimum = rcvDist * epsilon;
    double tMaximum = rcvDist;
    const AxisAlignedBoundingBox *boundingBox = &geometry->boundingBox;

    // Check ray/bounding volume intersection and compute feature size of occluder
    Vector3Dd vectorTmp;
    const GalerkinElement *cluster = static_cast<GalerkinElement *>(geometry->radianceData);

    vectorTmp = ray->getOrigin().add(ray->getDirection().multiply(static_cast<double>(tMinimum)));
    if ( !boundingBox->containsPointWithTolerance(vectorTmp, 0.0) ) {
        if ( !boundingBox->clipRaySegment(*ray, &tMinimum, &tMaximum, epsilon) ) {
            // Ray doesn't intersect the bounding box of the Geometry within
            // distance interval tMinimum ... tMaximum
            return 1.0;
        }

        if ( cluster ) {
            // Compute feature size using equivalent blocker size of the occluder
            double t = (tMinimum + tMaximum) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
            fSize = srcSize + rcvDist / t * (cluster->getBlockerSize() - srcSize);
        }
    }

    if ( fSize < minimumFeatureSize ) {
        double kappa = 0.0;

        double vol =
                (boundingBox->extent(0) + epsilon) *
                (boundingBox->extent(1) + epsilon) *
                (boundingBox->extent(2) + epsilon);

        if ( cluster != nullptr ) {
            kappa = cluster->getArea() / (4.0 * vol);
        }
        return java::Math::exp(-kappa * (tMaximum - tMinimum));
    } else {
        if ( geometry->isCompound() ) {
            java::ArrayList<RpkGeometry *> *geometryList = RpkGeometry::primitiveListCopy(geometry);
            double visibility = FormFactorClusteredStrategy::geomListMultiResolutionVisibility(
                geometryList, shadowCache, ray, rcvDist, srcSize, minimumFeatureSize, exclusions, epsilon);
            delete geometryList;
            return visibility;
        } else {
            RpkRayHit hitStore;
            const RpkRayHit *hit = RpkGeometry::patchListIntersect(
                    RpkGeometry::patchListReference(geometry),
                    ray,
                    rcvDist * epsilon,
                    &rcvDist,
                    RayHitFlag::FRONT | RayHitFlag::ANY,
                    &hitStore,
                    exclusions);

            if ( hit != nullptr ) {
                shadowCache->addToShadowCache(hit->getPatch());
                return 0.0;
            } else {
                return 1.0;
            }
        }
    }
}
