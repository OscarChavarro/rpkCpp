package vsdk.toolkit.galerkin;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.scene.RadianceHierarchyLink;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.galerkin.hierarchicalModel.Interaction;

/**
Read-only view of the Galerkin element hierarchy of a solve (see
RadianceHierarchyView): the elements given to it are GalerkinElements of the
state, and the links are the interactions kept with them
*/
public final class GalerkinHierarchyView implements RadianceHierarchyView {
    private final GalerkinState galerkinState;

    public GalerkinHierarchyView(GalerkinState inGalerkinState) {
        galerkinState = inGalerkinState;
    }

    private static GalerkinElement galerkinElement(RpkElement element) {
        return (GalerkinElement)element;
    }

    /**
    Top-level element of the patch of a surface element (whose reflectance the
    ambient term uses), or null for a cluster element or an unbound patch
    */
    private GalerkinElement topLevelElementOf(GalerkinElement element) {
        return element.getPatch() == null ? null : (GalerkinElement)galerkinState.boundElement(element.getPatch());
    }

    @Override
    public ToneMappingContext getToneMapping() {
        return galerkinState.toneMapOptions;
    }

    @Override
    public Patch getPatch(RpkElement element) {
        return galerkinElement(element).getPatch();
    }

    @Override
    public int getVertices(RpkElement element, Vector3Dd[] points) {
        return galerkinElement(element).vertices(points);
    }

    @Override
    public Vector3Dd getMidPoint(RpkElement element) {
        return galerkinElement(element).midPoint();
    }

    @Override
    public AxisAlignedBoundingBox getClusterBounds(RpkElement element) {
        return galerkinElement(element).getGeometry().getBoundingBox();
    }

    @Override
    public ColorRgb getDisplayRadiance(RpkElement element) {
        final GalerkinElement galerkin = galerkinElement(element);
        ColorRgb radiance = new ColorRgb();
        if ( galerkin.getRadiance() != null ) {
            radiance = galerkin.getRadiance()[0].toColorRgb();
        }

        final GalerkinElement topLevelElement = topLevelElementOf(galerkin);
        if ( galerkinState.useAmbientRadiance != 0 && topLevelElement != null ) {
            final ColorRgb rho = topLevelElement.getRd().toColorRgb();
            final ColorRgb ambient = galerkinState.ambientRadiance;
            radiance = new ColorRgb(rho.getR() * ambient.getR() + radiance.getR(),
                                    rho.getG() * ambient.getG() + radiance.getG(),
                                    rho.getB() * ambient.getB() + radiance.getB());
        }
        return radiance;
    }

    @Override
    public ColorRgb getDisplayRadianceAt(RpkElement element, double u, double v) {
        final GalerkinElement galerkin = galerkinElement(element);
        ColorRgb radiance = GalerkinBasis.radianceAtPoint(galerkin, galerkin.getRadiance(), u, v);

        final GalerkinElement topLevelElement = topLevelElementOf(galerkin);
        if ( galerkinState.useAmbientRadiance != 0 && topLevelElement != null ) {
            final ColorRgb reflectivity = topLevelElement.getRd().toColorRgb();
            final ColorRgb ambientRadiance = galerkinState.ambientRadiance;
            final ColorRgb ambient = new ColorRgb(reflectivity.getR() * ambientRadiance.getR(),
                                                  reflectivity.getG() * ambientRadiance.getG(),
                                                  reflectivity.getB() * ambientRadiance.getB());
            radiance = radiance.add(ambient);
        }
        return radiance;
    }

    @Override
    public int getNumberOfLinks(RpkElement element) {
        return galerkinElement(element).getNumberOfInteractions();
    }

    @Override
    public RadianceHierarchyLink getLink(RpkElement element, int index) {
        final Interaction interaction = galerkinElement(element).getInteraction(index);
        if ( interaction == null ) {
            return new RadianceHierarchyLink();
        }
        return new RadianceHierarchyLink(
            interaction.getRow(),
            interaction.getSourceElement(),
            interaction.getReceiverElement());
    }

    @Override
    public ColorRgb getRadiance(RpkElement element) {
        final GalerkinElement galerkin = galerkinElement(element);
        return galerkin.getRadiance() == null ? null : galerkin.getRadiance()[0].toColorRgb();
    }
}
