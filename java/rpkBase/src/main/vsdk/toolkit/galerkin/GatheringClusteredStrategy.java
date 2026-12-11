package vsdk.toolkit.galerkin;

import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.galerkin.linking.LinkingClusteredStrategy;
import vsdk.toolkit.galerkin.refinement.HierarchicalRefinementStrategy;
import vsdk.toolkit.render.Potential;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.environment.geometry.elements.Patch;

public final class GatheringClusteredStrategy extends GatheringStrategy {
    private static double updatePotential(GalerkinElement cluster) {
        if ( (cluster.getFlags() & ElementFlags.IS_CLUSTER_MASK) != 0 ) {
            cluster.setPotential(0.0);
            for ( int i = 0; cluster.getIrregularSubElements() != null && i < cluster.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subCluster = (GalerkinElement)cluster.getIrregularSubElements().get(i);
                cluster.setPotential(cluster.getPotential() + (subCluster.getArea() * GatheringClusteredStrategy.updatePotential(subCluster)));
            }
            cluster.setPotential(cluster.getPotential() / (cluster.getArea()));
        }
        return cluster.getPotential();
    }

    private static void updateClusterDirectPotential(GalerkinElement element, double potentialIncrement) {
        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                GatheringClusteredStrategy.updateClusterDirectPotential((GalerkinElement)element.getRegularSubElements()[i], potentialIncrement);
            }
        }
        element.setDirectPotential(element.getDirectPotential() + (potentialIncrement));
        element.setPotential(element.getPotential() + (potentialIncrement));
    }

    public GatheringClusteredStrategy() {
    }

    @Override
    public boolean doGatheringIteration(Scene scene, GalerkinState galerkinState, boolean backfaceCulling, double epsilon) {
        if ( galerkinState.importanceDriven != 0
             && (galerkinState.iterationNumber <= 1 || scene.isCameraChanged()) ) {
            Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                Patch patch = scene.patchList.get(i);
                GalerkinElement top = galerkinState.topLevelElement(patch);
                double potentialIncrement = scene.getDirectPotentials().get(patch.getFaceIndex()) - top.getDirectPotential();
                GatheringClusteredStrategy.updateClusterDirectPotential(top, potentialIncrement);
            }
            GatheringClusteredStrategy.updatePotential(galerkinState.topCluster);
            scene.acceptCameraChange();
        }

        System.out.printf("Galerkin (clustered) iteration %d\n", galerkinState.iterationNumber);

        // Initial linking stage is replaced by the creation of a self-link between
        // the whole scene and itself
        if ( galerkinState.iterationNumber <= 1 ) {
            LinkingClusteredStrategy.createInitialLinks(galerkinState.topCluster, GalerkinRole.RECEIVER, galerkinState);
        }

        double userErrorThreshold = galerkinState.relLinkErrorThreshold;

        // Refines and computes light transport over the refined links
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.PARALLEL_JACOBI ) {
            HierarchicalRefinementStrategy.refineInteractionsInParallel(scene, galerkinState.topCluster, galerkinState, epsilon);
        }
        else {
            HierarchicalRefinementStrategy.refineInteractions(scene, galerkinState.topCluster, galerkinState, epsilon);
        }

        galerkinState.relLinkErrorThreshold = userErrorThreshold;

        // Push received radiance down and pull up
        GalerkinBasis.pushPullRadiance(galerkinState.topCluster, galerkinState, epsilon);

        if ( galerkinState.importanceDriven != 0 ) {
            GatheringStrategy.pushPullPotential(galerkinState.topCluster, 0.0, scene.getDirectPotentials());
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.ambientRadiance = new ColorRgb(0.0, 0.0, 0.0);

        // Update the display colors of the patches
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            GalerkinRadianceMethod.recomputePatchColor(scene.patchList.get(i), scene.getFaceColors());
        }
        return false; // Never done
    }
}
