package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;

public final class ProjectedAreaAccumulator implements ClusterLeafOperation {
    private double totalProjectedArea;

    public ProjectedAreaAccumulator() {
        totalProjectedArea = 0.0;
    }

    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon) {
        totalProjectedArea += ClusterTraversalStrategy.surfaceProjectedAreaToSamplePoint(galerkinElement, epsilon);
    }

    public double getTotalProjectedArea() {
        return totalProjectedArea;
    }
}
