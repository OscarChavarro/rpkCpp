package vsdk.toolkit.galerkin;

import vsdk.toolkit.scene.DirectPotentialTable;
import vsdk.toolkit.galerkin.hierarchicalModel.ColorRgbMath;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.linking.LinkingClusteredStrategy;
import vsdk.toolkit.galerkin.linking.LinkingSimpleStrategy;
import vsdk.toolkit.galerkin.refinement.HierarchicalRefinementStrategy;
import vsdk.toolkit.render.Potential;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.environment.geometry.elements.Patch;

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
See [COHE1993].5.3.3. section
*/
public class ShootingStrategy {
    private static double galerkinGetPotential(GalerkinState galerkinState, Patch patch) {
        return galerkinState.topLevelElement(patch).getPotential();
    }

    private static double galerkinGetUnShotPotential(GalerkinState galerkinState, Patch patch) {
        return galerkinState.topLevelElement(patch).getUnShotPotential();
    }

    private static Patch chooseRadianceShootingPatch(ArrayList<Patch> scenePatches, DirectPotentialTable directPotentials, GalerkinState galerkinState) {
        Patch shootingPatch = null;
        Patch potentialShootingPatch = null;
        double maximumPower = 0.0;
        double maximumPowerImportance = 0.0;

        for ( int i = 0; scenePatches != null && i < scenePatches.size(); i++ ) {
            Patch patch = scenePatches.get(i);
            double power = (double)(Math.PI * patch.getArea() * galerkinState.topLevelElement(patch).getUnShotRadiance()[0].sumAbsComponents());
            if ( power > maximumPower ) {
                shootingPatch = patch;
                maximumPower = power;
            }

            if ( galerkinState.importanceDriven != 0 ) {
                // For importance-driven progressive refinement radiosity, choose the patch
                // with highest indirectly received potential times power.
                double powerImportance = (galerkinGetPotential(galerkinState, patch) - directPotentials.get(patch.getFaceIndex())) * power;
                if ( powerImportance > maximumPowerImportance ) {
                    potentialShootingPatch = patch;
                    maximumPowerImportance = powerImportance;
                }
            }
        }

        if ( galerkinState.importanceDriven != 0 && potentialShootingPatch != null ) {
            return potentialShootingPatch;
        }
        return shootingPatch;
    }

    private static void clearUnShotRadianceAndPotential(GalerkinElement elem) {
        if ( elem.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                clearUnShotRadianceAndPotential((GalerkinElement)elem.getRegularSubElements()[i]);
            }
        }

        for ( int i = 0; elem.getIrregularSubElements() != null && i < elem.getIrregularSubElements().size(); i++ ) {
            clearUnShotRadianceAndPotential((GalerkinElement)elem.getIrregularSubElements().get(i));
        }

        ColorRgbMath.arrayClear(elem.getUnShotRadiance(), elem.getBasisSize());
        elem.setUnShotPotential(0.0);
    }

    private static void patchPropagateUnShotRadianceAndPotential(
        Scene scene,
        Patch patch,
        GalerkinState galerkinState,
        double epsilon)
    {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);

        if ( (topLevelElement.getFlags() & ElementFlags.INTERACTIONS_CREATED_MASK) == 0 ) {
            if ( galerkinState.clustered != 0 ) {
                LinkingClusteredStrategy.createInitialLinks(topLevelElement, GalerkinRole.SOURCE, galerkinState);
            }
            else {
                LinkingSimpleStrategy.createInitialLinks(scene, galerkinState, GalerkinRole.SOURCE, topLevelElement, epsilon);
            }
            topLevelElement.setFlags(topLevelElement.getFlags() | (ElementFlags.INTERACTIONS_CREATED_MASK));
        }

        HierarchicalRefinementStrategy.refineInteractions(scene, topLevelElement, galerkinState, epsilon);
        clearUnShotRadianceAndPotential(topLevelElement);
    }

    private static double shootingPushPullPotential(GalerkinElement element, double down) {
        down += element.getReceivedPotential() / element.getArea();
        element.setReceivedPotential(0.0);

        double up = 0.0;

        if ( element.getRegularSubElements() == null && element.getIrregularSubElements() == null ) {
            up = down;
        }

        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * shootingPushPullPotential((GalerkinElement)element.getRegularSubElements()[i], down);
            }
        }

        if ( element.getIrregularSubElements() != null ) {
            for ( int j = 0; element.getIrregularSubElements() != null && j < element.getIrregularSubElements().size(); j++ ) {
                GalerkinElement subElement = (GalerkinElement)element.getIrregularSubElements().get(j);
                if ( !element.isCluster() ) {
                    down = 0.0;
                }
                up += subElement.getArea() / element.getArea() * shootingPushPullPotential(subElement, down);
            }
        }

        element.setPotential(element.getPotential() + (up));
        element.setUnShotPotential(element.getUnShotPotential() + (up));
        return up;
    }

    private static void patchUpdateRadianceAndPotential(Patch patch, GalerkinState galerkinState, double epsilon) {
        GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);

        if ( galerkinState.importanceDriven != 0 ) {
            shootingPushPullPotential(topLevelElement, 0.0);
        }
        GalerkinBasis.pushPullRadiance(topLevelElement, galerkinState, epsilon);

        galerkinState.ambientRadiance = galerkinState.ambientRadiance.addScaled(patch.getArea(), galerkinState.topLevelElement(patch).getUnShotRadiance()[0].toColorRgb());
    }

    private static void doPropagate(Scene scene, Patch shootingPatch, GalerkinState galerkinState, double epsilon) {
        // Propagate the un-shot power of the shooting patch into the environment.
        patchPropagateUnShotRadianceAndPotential(scene, shootingPatch, galerkinState, epsilon);

        // Recompute the colors of all patches, not only the patches that received
        // radiance from the shooting patch, since the ambient term has also changed.
        if ( galerkinState.clustered != 0 ) {
            if ( galerkinState.importanceDriven != 0 ) {
                shootingPushPullPotential(galerkinState.topCluster, 0.0);
            }
            GalerkinBasis.pushPullRadiance(galerkinState.topCluster, galerkinState, epsilon);
            galerkinState.ambientRadiance = galerkinState.topCluster.getUnShotRadiance()[0].toColorRgb();
        }
        else {
            galerkinState.ambientRadiance = new ColorRgb(0.0, 0.0, 0.0);
            for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                patchUpdateRadianceAndPotential(scene.patchList.get(i), galerkinState, epsilon);
            }
            galerkinState.ambientRadiance = galerkinState.ambientRadiance.multiply(1.0 / scene.getRadiometry().getTotalArea());
        }

        for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
            GalerkinRadianceMethod.recomputePatchColor(scene.patchList.get(i), scene.getFaceColors());
        }
    }

    private static boolean propagateRadiance(Scene scene, GalerkinState galerkinState, double epsilon) {
        Patch shootingPatch = chooseRadianceShootingPatch(scene.patchList, scene.getDirectPotentials(), galerkinState);
        if ( shootingPatch == null ) {
            return true;
        }

        doPropagate(scene, shootingPatch, galerkinState, epsilon);
        return false;
    }

    private static void clusterUpdatePotential(GalerkinElement clusterElement) {
        if ( clusterElement.isCluster() ) {
            clusterElement.setPotential(0.0);
            clusterElement.setUnShotPotential(0.0);
            for ( int i = 0; clusterElement.getIrregularSubElements() != null && i < clusterElement.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subCluster = (GalerkinElement)clusterElement.getIrregularSubElements().get(i);
                clusterUpdatePotential(subCluster);
                clusterElement.setPotential(clusterElement.getPotential() + (subCluster.getArea() * subCluster.getPotential()));
                clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() + (subCluster.getArea() * subCluster.getUnShotPotential()));
            }
            clusterElement.setPotential(clusterElement.getPotential() / (clusterElement.getArea()));
            clusterElement.setUnShotPotential(clusterElement.getUnShotPotential() / (clusterElement.getArea()));
        }
    }

    private static Patch choosePotentialShootingPatch(ArrayList<Patch> scenePatches, GalerkinState galerkinState) {
        double maximumImportance = 0.0;
        Patch shootingPatch = null;

        for ( int i = 0; scenePatches != null && i < scenePatches.size(); i++ ) {
            Patch patch = scenePatches.get(i);
            double importance = (double)(patch.getArea() * Math.abs(galerkinGetUnShotPotential(galerkinState, patch)));
            if ( importance > maximumImportance ) {
                shootingPatch = patch;
                maximumImportance = importance;
            }
        }

        return shootingPatch;
    }

    private static void propagatePotential(Scene scene, GalerkinState galerkinState, double epsilon) {
        Patch shootingPatch = choosePotentialShootingPatch(scene.patchList, galerkinState);
        if ( shootingPatch != null ) {
            doPropagate(scene, shootingPatch, galerkinState, epsilon);
        }
        else {
            System.err.printf("No patches with un-shot potential??\n");
        }
    }

    private static void shootingUpdateDirectPotential(GalerkinElement galerkinElement, double potentialIncrement) {
        if ( galerkinElement.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                shootingUpdateDirectPotential((GalerkinElement)galerkinElement.getRegularSubElements()[i], potentialIncrement);
            }
        }
        galerkinElement.setDirectPotential(galerkinElement.getDirectPotential() + (potentialIncrement));
        galerkinElement.setPotential(galerkinElement.getPotential() + (potentialIncrement));
        galerkinElement.setUnShotPotential(galerkinElement.getUnShotPotential() + (potentialIncrement));
    }

    public static boolean doShootingStep(Scene scene, GalerkinState galerkinState, boolean backfaceCulling, double epsilon) {
        if ( galerkinState.importanceDriven != 0 ) {
            if ( galerkinState.iterationNumber <= 1 || scene.isCameraChanged() ) {
                Potential.updateDirectPotential(scene, backfaceCulling, epsilon);
                for ( int i = 0; scene.patchList != null && i < scene.patchList.size(); i++ ) {
                    Patch patch = scene.patchList.get(i);
                    GalerkinElement topLevelElement = GalerkinElement.fromPatch(galerkinState, patch);
                    double potentialIncrement = scene.getDirectPotentials().get(patch.getFaceIndex()) - topLevelElement.getDirectPotential();
                    shootingUpdateDirectPotential(topLevelElement, potentialIncrement);
                }
                scene.acceptCameraChange();
                if ( galerkinState.clustered != 0 ) {
                    clusterUpdatePotential(galerkinState.topCluster);
                }
            }
            propagatePotential(scene, galerkinState, epsilon);
        }
        return propagateRadiance(scene, galerkinState, epsilon);
    }
}
