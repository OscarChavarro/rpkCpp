package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.PhongMaterial;
import vsdk.toolkit.raycasting.common.PathRayType;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RadianceMethod;

/**
Le Spar : Uses emission ase stored radiance. Allows sampling of
all bidirectional paths
*/
public final class LeSpar extends Spar {
    @Override
    public void init(SparConfig sparConfig, RadianceMethod radianceMethod) {
        super.init(sparConfig, radianceMethod);

        // Disjoint path group for BPT
        if ( sparConfig.baseConfig.doLe != 0 ) {
            parseAndInit(SparPathGroup.DISJOINT_GROUP, sparConfig.baseConfig.leRegExp);
        }

        if ( sparConfig.baseConfig.doWeighted != 0 ) {
            parseAndInit(SparPathGroup.LD_GROUP, sparConfig.baseConfig.wleRegExp);
            m_sparList[SparPathGroup.LD_GROUP].addFirst(sparConfig.ldSpar);
        }
    }

    @Override
    public ColorRgb handlePath(SparConfig config, BiPath path) {
        if ( config.baseConfig.doLe == 0 ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        final ColorRgb color = evalFunction(config, m_contrib[SparPathGroup.DISJOINT_GROUP], path);

        if ( color.average() <= ZERO_EPSILON ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        return color.multiply(evalPdfAndWeight(config, path) * path.computeTotalGeomFactor());
    }

    /**
    Standard bidirectional path tracing pdf and weights
    */
    @Override
    public double evalPdfAndWeight(SparConfig config, BiPath path) {
        return path.evalPdfAndWeight(config.baseConfig, null, null);
    }

    /**
    If the node is on a light source or on the background, the correct value was
    already filled in, otherwise any current value is made zero
    */
    @Override
    public void getStoredRadiance(SparConfig config, SimpleRaytracingPathNode node) {
        if ( node.m_rayType == PathRayType.ENVIRONMENT ) {
            return;
        }

        final PhongMaterial material = node.m_hit.getMaterial();

        if ( material == null || !material.hasEmission() ) {
            node.m_bsdfComp.Clear();
        }
    }
}
