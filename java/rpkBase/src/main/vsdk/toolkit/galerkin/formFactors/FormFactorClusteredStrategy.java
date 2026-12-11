package vsdk.toolkit.galerkin.formFactors;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import java.util.ArrayList;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.environment.geometry.elements.RayExclusionSet;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;
import vsdk.toolkit.galerkin.shaftCulling.ShadowCache;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.skin.RpkGeometry;

public class FormFactorClusteredStrategy {
    public static void doConstantAreaToAreaFormFactor(
        Interaction link,
        CubatureRule cubatureRuleRcv,
        CubatureRule cubatureRuleSrc,
        double[][] Gxy)
    {
        GalerkinElement receiverElement = link.getReceiverElement();
        GalerkinElement sourceElement = link.getSourceElement();
        double Gx;
        double G = 0.0;
        double gMin = Numeric.HUGE_DOUBLE_VALUE;
        double gMax = -Numeric.HUGE_DOUBLE_VALUE;

        for ( int k = 0; k < cubatureRuleRcv.getNumberOfNodes(); k++ ) {
            Gx = 0.0;
            for ( int l = 0; l < cubatureRuleSrc.getNumberOfNodes(); l++ ) {
                Gx += cubatureRuleSrc.getWeight(l) * Gxy[k][l];
            }
            Gx *= sourceElement.getArea();

            G += cubatureRuleRcv.getWeight(k) * Gx;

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

        link.setK(0, (double)(receiverElement.getArea() * G));

        link.setDeltaK((double)(G - gMin));
        if ( gMax - G > link.getDeltaK() ) {
            link.setDeltaK((double)(gMax - G));
        }
        link.setNumberOfReceiverCubaturePositions((byte)1);
    }

    public static double geomListMultiResolutionVisibility(
        ArrayList<RpkGeometry> geometryOccluderList,
        ShadowCache shadowCache,
        Ray ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        RayExclusionSet exclusions,
        double epsilon)
    {
        double vis = 1.0;
        for ( int i = 0; geometryOccluderList != null && i < geometryOccluderList.size(); i++ ) {
            double v = FormFactorClusteredStrategy.geometryMultiResolutionVisibility(
                shadowCache, geometryOccluderList.get(i), ray, rcvDist, srcSize, minimumFeatureSize, exclusions, epsilon);
            if ( v < epsilon ) {
                return 0.0;
            } else {
                vis *= v;
            }
        }
        return vis;
    }

    public static double geometryMultiResolutionVisibility(
        ShadowCache shadowCache,
        RpkGeometry geometry,
        Ray ray,
        double rcvDist,
        double srcSize,
        double minimumFeatureSize,
        RayExclusionSet exclusions,
        double epsilon)
    {
        if ( exclusions.excludesGeometry(geometry) ) {
            return 1.0;
        }

        if ( !geometry.bounded ) {
            Logger.reportMessage(null, Logger.FATAL_ERROR, "geometryMultiResolutionVisibility", "Don't know what to do with unbounded geoms");
        }

        double fSize = Double.MAX_VALUE;
        // Java: one-cell arrays for the C++ in-out pointers of clipRaySegment
        double[] tMinimum = {rcvDist * epsilon};
        double[] tMaximum = {rcvDist};
        final AxisAlignedBoundingBox boundingBox = geometry.boundingBox;
        Vector3Dd vectorTmp;
        final GalerkinElement cluster = (GalerkinElement)geometry.radianceData;

        vectorTmp = ray.getOrigin().add(ray.getDirection().multiply((double)tMinimum[0]));
        if ( !boundingBox.containsPointWithTolerance(vectorTmp, 0.0) ) {
            if ( !boundingBox.clipRaySegment(ray, tMinimum, tMaximum, epsilon) ) {
                return 1.0;
            }
            if ( cluster != null ) {
                double t = (tMinimum[0] + tMaximum[0]) / 2.0; // Put the centre of the equivalent blocker halfway tMinimum and tMaximum
                fSize = srcSize + rcvDist / t * (cluster.getBlockerSize() - srcSize);
            }
        }

        if ( fSize < minimumFeatureSize ) {
            double kappa = 0.0;
            double vol =
                    (boundingBox.extent(0) + epsilon) *
                    (boundingBox.extent(1) + epsilon) *
                    (boundingBox.extent(2) + epsilon);
            if ( cluster != null ) {
                kappa = cluster.getArea() / (4.0 * vol);
            }
            return Math.exp(-kappa * (tMaximum[0] - tMinimum[0]));
        } else {
            if ( geometry.isCompound() ) {
                ArrayList<RpkGeometry> geometryList = RpkGeometry.primitiveListCopy(geometry);
                return FormFactorClusteredStrategy.geomListMultiResolutionVisibility(
                    geometryList, shadowCache, ray, rcvDist, srcSize, minimumFeatureSize, exclusions, epsilon);
            } else {
                RpkRayHit hitStore = new RpkRayHit();
                double[] maximumDistance = {rcvDist};
                RpkRayHit hit = RpkGeometry.patchListIntersect(
                        RpkGeometry.patchListReference(geometry),
                        ray,
                        rcvDist * epsilon,
                        maximumDistance,
                        RayHitFlag.FRONT | RayHitFlag.ANY,
                        hitStore,
                        exclusions);
                if ( hit != null ) {
                    shadowCache.addToShadowCache(hit.getPatch());
                    return 0.0;
                } else {
                    return 1.0;
                }
            }
        }
    }
}
