package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.galerkin.hierarchicalModel.ColorRgbMath;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.ElementFlags;
import vsdk.toolkit.skin.RpkGeometry;
import vsdk.toolkit.environment.geometry.elements.Patch;

public class ClusterCreationStrategy {
    private static ArrayList<GalerkinElement> irregularElementsToDelete = null;
    private static ArrayList<GalerkinElement> hierarchyElements = null;

    private static void addElementToIrregularChildrenDeletionCache(GalerkinElement galerkinElement) {
        if ( irregularElementsToDelete == null ) {
            irregularElementsToDelete = new ArrayList<>();
        }
        irregularElementsToDelete.add(galerkinElement);
    }

    private static void addElementToHierarchiesDeletionCache(GalerkinElement galerkinElement) {
        if ( hierarchyElements == null ) {
            hierarchyElements = new ArrayList<>();
        }
        hierarchyElements.add(galerkinElement);
    }

    /**
Creates a cluster hierarchy for the Geometry and adds it to the sub-cluster list of the
given parent cluster
*/
    private static void geomAddClusterChild(RpkGeometry geometry, GalerkinElement galerkinElement, GalerkinState galerkinState) {
        GalerkinElement cluster = ClusterCreationStrategy.createClusterHierarchy(geometry, galerkinState);

        if ( galerkinElement.getIrregularSubElements() == null ) {
            galerkinElement.setIrregularSubElements(new ArrayList<>());
            ClusterCreationStrategy.addElementToIrregularChildrenDeletionCache(galerkinElement);
        }
        galerkinElement.getIrregularSubElements().add(cluster);
        if ( cluster != null ) {
            cluster.setParent(galerkinElement);
        }
    }

    /**
Adds the toplevel (surface) element of the patch to the list of irregular
sub-elements of the galerkinElement
*/
    private static void patchAddClusterChild(Patch patch, GalerkinElement galerkinElement) {
        GalerkinElement surfaceElement = galerkinElement.getGalerkinState().topLevelElement(patch);

        if ( galerkinElement.getIrregularSubElements() == null ) {
            galerkinElement.setIrregularSubElements(new ArrayList<>());
            ClusterCreationStrategy.addElementToIrregularChildrenDeletionCache(galerkinElement);
        }
        galerkinElement.getIrregularSubElements().add(surfaceElement);
        surfaceElement.setParent(galerkinElement);
    }

    /**
Initializes the galerkinElement element. Called bottom-up: first the
lowest level clusters and so up
*/
    private static void clusterInit(GalerkinElement galerkinElement, GalerkinState galerkinState) {
        // Total area of surfaces inside the galerkinElement is sum of the areas of the sub-clusters + pull radiance
        galerkinElement.setArea(0.0);
        galerkinElement.setNumberOfPatches(0);
        galerkinElement.setMinimumArea(Double.MAX_VALUE);
        ColorRgbMath.arrayClear(galerkinElement.getRadiance(), galerkinElement.getBasisSize());
        double[] emittance = {galerkinElement.getEd().getR(), galerkinElement.getEd().getG(), galerkinElement.getEd().getB()};
        for ( int i = 0;
              galerkinElement.getIrregularSubElements() != null && i < galerkinElement.getIrregularSubElements().size();
              i++ ) {
            GalerkinElement subCluster = (GalerkinElement)galerkinElement.getIrregularSubElements().get(i);
            galerkinElement.setArea(galerkinElement.getArea() + (subCluster.getArea()));
            galerkinElement.setNumberOfPatches(galerkinElement.getNumberOfPatches() + (subCluster.getNumberOfPatches()));
            galerkinElement.getRadiance()[0].set(galerkinElement.getRadiance()[0].addScaled(subCluster.getArea(), subCluster.getRadiance()[0]));
            if ( subCluster.getMinimumArea() < galerkinElement.getMinimumArea() ) {
                galerkinElement.setMinimumArea(subCluster.getMinimumArea());
            }
            galerkinElement.setFlags(galerkinElement.getFlags() | ((subCluster.getFlags() & ElementFlags.IS_LIGHT_SOURCE_MASK)));
            emittance[0] += subCluster.getArea() * subCluster.getEd().getR();
            emittance[1] += subCluster.getArea() * subCluster.getEd().getG();
            emittance[2] += subCluster.getArea() * subCluster.getEd().getB();
        }
        galerkinElement.getRadiance()[0].set(galerkinElement.getRadiance()[0].multiply(1.0 / galerkinElement.getArea()));
        final double emittanceScale = 1.0 / galerkinElement.getArea();
        galerkinElement.setEd(new ColorRgb(emittance[0] * emittanceScale, emittance[1] * emittanceScale, emittance[2] * emittanceScale));

        // Also pull un-shot radiance for the "shooting" methods
        if ( galerkinState.galerkinIterationMethod == GalerkinIterationMethod.SOUTH_WELL ) {
            ColorRgbMath.arrayClear(galerkinElement.getUnShotRadiance(), galerkinElement.getBasisSize());
            for ( int i = 0;
                  galerkinElement.getIrregularSubElements() != null && i < galerkinElement.getIrregularSubElements().size();
                  i++ ) {
                GalerkinElement subCluster = (GalerkinElement)galerkinElement.getIrregularSubElements().get(i);
                galerkinElement.getUnShotRadiance()[0].set(galerkinElement.getUnShotRadiance()[0].addScaled(subCluster.getArea(), subCluster.getUnShotRadiance()[0]));
            }
            galerkinElement.getUnShotRadiance()[0].set(galerkinElement.getUnShotRadiance()[0].multiply(1.0 / galerkinElement.getArea()));
        }

        // Compute equivalent blocker (or blocker complement) size for multi-resolution visibility
        galerkinElement.setBlockerSize(galerkinElement.getGeometry().boundingBox.maxExtent());
    }

    /**
Creates a cluster for the Geometry, recurse for the children geometries, initializes and
returns the created cluster.

Note that geometry is always of types Compound or PatchSet.
*/
    public static GalerkinElement createClusterHierarchy(RpkGeometry geometry, GalerkinState galerkinState) {
        if ( geometry == null ) {
            return null;
        }

        // Parent element
        GalerkinElement newGalerkinElement = new GalerkinElement(geometry, galerkinState);
        ClusterCreationStrategy.addElementToHierarchiesDeletionCache(newGalerkinElement);

        geometry.radianceData = newGalerkinElement;

        // Recursively creates list of sub-clusters
        if ( geometry.isCompound() ) {
            ArrayList<RpkGeometry> geometryList = RpkGeometry.primitiveListCopy(geometry);
            for ( int i = 0; geometryList != null && i < geometryList.size(); i++ ) {
                geomAddClusterChild(geometryList.get(i), newGalerkinElement, galerkinState);
            }
        }
        else {
            ArrayList<Patch> patchList = RpkGeometry.patchListReference(geometry);
            for ( int i = 0; patchList != null && i < patchList.size(); i++ ) {
                patchAddClusterChild(patchList.get(i), newGalerkinElement);
            }
        }

        ClusterCreationStrategy.clusterInit(newGalerkinElement, galerkinState);

        return newGalerkinElement;
    }

    public static void freeClusterElements() {
        if ( irregularElementsToDelete != null ) {
            for ( int i = 0; i < irregularElementsToDelete.size(); i++ ) {
                GalerkinElement element = irregularElementsToDelete.get(i);
                element.setIrregularSubElements(null);
            }

            irregularElementsToDelete.clear();
            irregularElementsToDelete = null;
        }

        if ( hierarchyElements != null ) {
            for ( int i = 0; i < hierarchyElements.size(); i++ ) {
                // C++ deletes the element; destroy() leaves an already destroyed one alone
                hierarchyElements.get(i).destroy();
            }
            hierarchyElements.clear();
            hierarchyElements = null;
        }
    }
}
