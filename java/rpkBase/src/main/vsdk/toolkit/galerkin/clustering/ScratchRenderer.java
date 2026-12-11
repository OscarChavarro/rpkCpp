package vsdk.toolkit.galerkin.clustering;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.raster.polygonScanConverter.PolygonVisibilityBuffer;
import vsdk.toolkit.environment.geometry.elements.Patch;

public final class ScratchRenderer implements ClusterLeafOperation {
    private final Vector3Dd eyePoint;
    private final PolygonVisibilityBuffer<GalerkinElement> target;

    public ScratchRenderer(Vector3Dd inEyePoint, PolygonVisibilityBuffer<GalerkinElement> inTarget) {
        eyePoint = inEyePoint;
        target = inTarget;
    }

    @Override
    public void apply(
        GalerkinElement galerkinElement,
        GalerkinState galerkinState,
        double epsilon)
    {
        Patch patch = galerkinElement.getPatch();
        Vector3Dd[] v = new Vector3Dd[4];

        // Backface culling test: only render the element if it is turned towards
        // the current eye point
        if ( patch.getNormal().dotProduct(eyePoint) + patch.getPlaneConstant() < epsilon ) {
            return;
        }

        for ( int i = 0; i < patch.getNumberOfVertices(); i++ ) {
            v[i] = new Vector3Dd(patch.getVertices()[i].point.x(), patch.getVertices()[i].point.y(), patch.getVertices()[i].point.z());
        }

        target.drawPolygon(patch.getNumberOfVertices(), v, galerkinElement);
    }
}
