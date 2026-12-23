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
    Interaction *link,
    const CubatureRule *cubatureRuleRcv,
    const CubatureRule *cubatureRuleSrc,
    double Gxy[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES])
{
    const GalerkinElement *receiverElement = link->getReceiverElement();
    const GalerkinElement *sourceElement = link->getSourceElement();
    double Gx;
    double G = 0.0;
    double gMin = KERNEL_BOUND_START;
    double gMax = -KERNEL_BOUND_START;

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

    link->getK()[0] = ((double)(receiverElement->getArea() * G));

    link->setDeltaK(((double)(G - gMin)));
    if ( gMax - G > link->getDeltaK() ) {
        link->setDeltaK(((double)(gMax - G)));
    }

    link->setNumORecvCbtrPstns(1);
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
    const GalerkinCandidateList *geometryOccluderList,
    ShadowCache *shadowCache,
    Ray *ray,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const GalerkinState *galerkinState,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    double vis = 1.0;

    for ( int i = 0; geometryOccluderList != NULL && i < geometryOccluderList->size(); i++ ) {
        double v = FormFactorClusteredStrategy::occluderMultiResVis(
            shadowCache, geometryOccluderList->getNode(i), geometryOccluderList, i,
            ray, rcvDist, srcSize, minimumFeatureSize, galerkinState, exclusions, epsilon);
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
    ShadowCache *shadowCache,
    const int node,
    const GalerkinCandidateList *candidates,
    const int entry,
    Ray *ray,
    double rcvDist,
    double srcSize,
    double minimumFeatureSize,
    const GalerkinState *galerkinState,
    const GalerkinRayExclusions &exclusions,
    double epsilon)
{
    const GalerkinGeometryTable *geometries = galerkinState->getGeometries();
    if ( exclusions.excludesNode(node) ) {
        return 1.0;
    }

    // A face set made by shaft culling is bounded and has no cluster element
    if ( node >= 0 && !geometries->isBounded(node) ) {
        Logger::reportMessage("FormFactorClusteredStrategy", Logger::FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
    }

    double fSize = Double::MAX_VALUE;
    double tMinimum = rcvDist * epsilon;
    double tMaximum = rcvDist;
    const AxisAlignedBoundingBox *boundingBox = node >= 0 ? &geometries->getBounds(node) : &candidates->getBounds(entry);

    // Check ray/bounding volume intersection and compute feature size of occluder
    Vector3Dd vectorTmp;
    const GalerkinElement *cluster = galerkinState->clusterElement(node);

    vectorTmp = ray->getOrigin().add(ray->getDirection().multiply(((double)(tMinimum))));
    if ( !boundingBox->containsPointWithTolerance(vectorTmp, 0.0) ) {
        if ( !boundingBox->clipRaySegment(*ray, &tMinimum, &tMaximum, epsilon) ) {
            // Ray doesn't intersect the bounding box of the occluder within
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

        if ( cluster != NULL ) {
            kappa = cluster->getArea() / (4.0 * vol);
        }
        return Math::exp(-kappa * (tMaximum - tMinimum));
    } else {
        if ( node >= 0 && geometries->isAggregate(node) ) {
            double vis = 1.0;
            for ( int i = 0; i < geometries->getNumberOfItems(node); i++ ) {
                double v = FormFactorClusteredStrategy::occluderMultiResVis(
                    shadowCache, geometries->getItem(node, i), NULL, -1,
                    ray, rcvDist, srcSize, minimumFeatureSize, galerkinState, exclusions, epsilon);
                if ( v < epsilon ) {
                    return 0.0;
                } else {
                    vis *= v;
                }
            }
            return vis;
        } else {
            const GalerkinFaceTable &faces = *galerkinState->getFaces();
            const int hit = node >= 0
                ? GalerkinOccluderTest::nodeFacesFirstHit(faces, *geometries, node, ray, rcvDist * epsilon, &rcvDist, exclusions)
                : GalerkinOccluderTest::faceSetFirstHit(faces, *candidates, entry, ray, rcvDist * epsilon, &rcvDist, exclusions);

            if ( hit >= 0 ) {
                shadowCache->addToShadowCache(hit);
                return 0.0;
            } else {
                return 1.0;
            }
        }
    }
}
