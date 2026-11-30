package vsdk.toolkit.galerkin.processing;

import vsdk.toolkit.scene.DirectPotentialTable;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.galerkin.GalerkinElement;
import vsdk.toolkit.galerkin.GalerkinState;
import vsdk.toolkit.scene.Scene;

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

/**
Numerical integration for Jacobi or Gauss-Seidel Galerkin radiosity.
See [COHE1993] section 5.3.2.
*/
public abstract class GatheringStrategy {
    protected static double pushPullPotential(GalerkinElement element, double down, DirectPotentialTable directPotentials) {
        down += element.getReceivedPotential() / element.getArea();
        element.setReceivedPotential(0.0);

        double up = 0.0;

        if ( element.getRegularSubElements() == null && element.getIrregularSubElements() == null ) {
            up = down + directPotentials.get(element.getPatch().getFaceIndex());
        }

        if ( element.getRegularSubElements() != null ) {
            for ( int i = 0; i < 4; i++ ) {
                up += 0.25 * GatheringStrategy.pushPullPotential((GalerkinElement)element.getRegularSubElements()[i], down, directPotentials);
            }
        }

        if ( element.getIrregularSubElements() != null ) {
            for ( int i = 0; element.getIrregularSubElements() != null && i < element.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subElement = (GalerkinElement)element.getIrregularSubElements().get(i);
                if ( !element.isCluster() ) {
                    down = 0.0;
                }
                up += subElement.getArea() / element.getArea() * GatheringStrategy.pushPullPotential(subElement, down, directPotentials);
            }
        }

        element.setPotential(up);
        return element.getPotential();
    }

    public GatheringStrategy() {
    }

    public abstract boolean doGatheringIteration(Scene scene, GalerkinState galerkinState, RendererConfiguration renderOptions, double epsilon);
}
