package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RadianceMethod;

/**
LD Spar : Uses direct diffuse as stored radiance. Allows sampling of
of eye paths. GetDirectRadiance is used as a readout function
*/
public final class LDSpar extends Spar {
    @Override
    public void init(SparConfig sparConfig, RadianceMethod radianceMethod) {
        super.init(sparConfig, radianceMethod);

        if ( !(sparConfig.baseConfig.doLD != 0 || sparConfig.baseConfig.doWeighted != 0) ) {
            return;
        }

        if ( radianceMethod == null ) {
            Logger.reportMessage(this, Logger.ERROR, "CLDSpar::mainInitApplication", "Galerkin Radiance method not active !");
        }

        // Overlap group
        if ( sparConfig.baseConfig.doLD != 0 ) {
            parseAndInit(SparPathGroup.DISJOINT_GROUP, sparConfig.baseConfig.ldRegExp);
        }

        if ( sparConfig.baseConfig.doWeighted != 0 ) {
            parseAndInit(SparPathGroup.LD_GROUP, sparConfig.baseConfig.wldRegExp);
            m_sparList[SparPathGroup.LD_GROUP].addFirst(sparConfig.leSpar);
        }
    }

    @Override
    public ColorRgb handlePath(SparConfig config, BiPath path) {
        // Only path tracing paths
        if ( path.m_lightSize != 0 || config.baseConfig.doLD == 0 ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        final ColorRgb color = evalFunction(config, m_contrib[SparPathGroup.DISJOINT_GROUP], path);

        if ( color.average() <= ZERO_EPSILON ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return color.multiply(evalPdfAndWeight(config, path) * path.computeTotalGeomFactor());
    }

    @Override
    public void getStoredRadiance(SparConfig config, SimpleRaytracingPathNode node) {
        node.m_bsdfComp.Clear();

        final Patch patch = node.m_hit.getPatch();

        if ( config.radianceMethod == null || patch == null ) {
            return;
        }

        // (u, v) coordinates of intersection point
        double[] u = {0.0};
        double[] v = {0.0};
        final Vector3Dd position = node.m_hit.getPoint();
        patch.uv(position, u, v);

        final ColorRgb radiance = config.radianceMethod.getRadiance(
            config.camera, patch, u[0], v[0], node.m_inDirF, config.rendererConfiguration, config.epsilon);

        node.m_bsdfComp.Fill(
            radiance.maximum(new ColorRgb(0.0, 0.0, 0.0)),
            ScatteringComponent.REFLECTION_DIFFUSE);
    }
}
