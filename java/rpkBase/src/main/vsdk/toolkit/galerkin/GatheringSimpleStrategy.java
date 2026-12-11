package vsdk.toolkit.galerkin;

import vsdk.toolkit.environment.geometry.elements.FaceColorTable;
import vsdk.toolkit.scene.DirectPotentialTable;
import vsdk.toolkit.common.color.ColorRgb;

import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.galerkin.linking.LinkingSimpleStrategy;
import vsdk.toolkit.galerkin.refinement.HierarchicalRefinementStrategy;
import vsdk.toolkit.render.Potential;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.environment.geometry.elements.Patch;

public final class GatheringSimpleStrategy extends GatheringStrategy {
    private static void patchUpdatePotential(Patch patch, DirectPotentialTable directPotentials, GalerkinState galerkinState) {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
        GatheringStrategy.pushPullPotential(topLevelElement, 0.0, directPotentials);
    }

    private static void patchUpdateRadiance(Patch patch, GalerkinState galerkinState, FaceColorTable faceColors, double epsilon) {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
        vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);
        GalerkinRadianceMethod.recomputePatchColor(patch, faceColors);
    }

    private static void patchLazyCreateInteractions(
        Scene scene,
        Patch patch,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);

        if ( !topLevelElement.getRadiance()[0].isBlack()
             && (topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks( scene, galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
        }
    }

    private static void patchGather(
        Patch patch,
        Scene scene,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);

        // Don't gather to patches without importance. This optimisation can not
        // be combined with lazy linking based on radiance
        if ( galerkinState.importanceDriven != 0
             && topLevelElement.getPotential() < scene.getDirectPotentials().getMaximumPotential() * epsilon ) {
            return;
        }

        if ( (galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL
              || galerkinState.lazyLinking == 0
              || galerkinState.importanceDriven != 0)
             && (topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            LinkingSimpleStrategy.createInitialLinks( scene, galerkinState, GalerkinRole.RECEIVER, topLevelElement, epsilon);
            topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
        }

        // Refine the interactions and compute light transport at the leaves
        HierarchicalRefinementStrategy.refineInteractions(scene, topLevelElement, galerkinState, epsilon);

        // Immediately convert received radiance into radiance, make the representation
        // consistent and recompute the color of the patch when doing Gauss-Seidel.
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ) {
            GatheringSimpleStrategy.patchUpdateRadiance(patch, galerkinState, scene.getFaceColors(), epsilon);
        }
    }

    public GatheringSimpleStrategy() {
    }

    @Override
    public boolean doGatheringIteration(Scene scene, GalerkinState galerkinState, boolean backfaceCulling, double epsilon) {
        if ( galerkinState.importanceDriven != 0
             && (galerkinState.iterationNumber <= 1 || scene.isCameraChanged()) ) {
            Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
            scene.acceptCameraChange();
        }

        // Not importance-driven Jacobi iterations with lazy linking
        if ( galerkinState.galerkinIterationMethod != GalerkinIterationMethod.GAUSS_SEIDEL
             && galerkinState.lazyLinking != 0
             && galerkinState.importanceDriven == 0 ) {
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                GatheringSimpleStrategy.patchLazyCreateInteractions( scene, scene.patchList.get(i), galerkinState, epsilon);
            }
        }

        // No visualisation with ambient term for gathering radiosity algorithms
        galerkinState.ambientRadiance = new ColorRgb(0.0, 0.0, 0.0);

        // One iteration = gather to all patches
        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            GatheringSimpleStrategy.patchGather(scene.patchList.get(i), scene, galerkinState, epsilon);
        }

        // Update the radiosity after gathering to all patches with Jacobi
        if ( galerkinState.isJacobi() ) {
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                GatheringSimpleStrategy.patchUpdateRadiance(scene.patchList.get(i), galerkinState, scene.getFaceColors(), epsilon);
            }
        }

        if ( galerkinState.importanceDriven != 0 ) {
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                GatheringSimpleStrategy.patchUpdatePotential(scene.patchList.get(i), scene.getDirectPotentials(), galerkinState);
            }
        }

        return false; // Never done, until we have a better criteria
    }
}
