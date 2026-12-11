package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;

public interface ClusterLeafOperation {
    void apply(GalerkinElement galerkinElement, GalerkinState galerkinState, double epsilon);
}
