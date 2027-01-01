package vsdk.toolkit.galerkin;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.scene.RadianceHierarchyLink;
import vsdk.toolkit.scene.RadianceHierarchyView;
import vsdk.toolkit.scene.Scene;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;

/**
Read-only view of the Galerkin element hierarchy of a solve (see
RadianceHierarchyView): the element numbers given to it are the numbers of
GalerkinElements in the GalerkinElementTable of the state, and the links are
the interactions kept with them
*/
public final class GalerkinHierarchyView implements RadianceHierarchyView {
    private final GalerkinState galerkinState;
    private Scene scene; // Not owned; the scene whose faces the solve sees
    private ToneMappingContext toneMapping; // Not owned; the one of the solve

    public GalerkinHierarchyView(GalerkinState inGalerkinState) {
        galerkinState = inGalerkinState;
        scene = null;
        toneMapping = null;
    }

    public void setScene(Scene inScene) {
        scene = inScene;
    }

    public void setToneMapping(ToneMappingContext inToneMapping) {
        toneMapping = inToneMapping;
    }

    private GalerkinElement galerkinElement(int element) {
        return galerkinState.getElements().getElement(element);
    }

    private static int numberOf(GalerkinElement element) {
        return element == null ? -1 : element.getNumber();
    }

    /**
    Top-level element of the patch of a surface element (whose reflectance the
    ambient term uses), or null for a cluster element or an unbound patch
    */
    private GalerkinElement topLevelElementOf(GalerkinElement element) {
        return element.getFaceIndex() < 0 ? null : galerkinState.topLevelElementOrNull(element.getFaceIndex());
    }

    @Override
    public ToneMappingContext getToneMapping() {
        return toneMapping;
    }

    @Override
    public int getTopLevelElement(Patch patch) {
        return patch == null ? -1 : numberOf(galerkinState.topLevelElementOrNull(patch.getFaceIndex()));
    }

    @Override
    public int getElementId(int element) {
        return galerkinElement(element).getId();
    }

    @Override
    public boolean isCluster(int element) {
        return galerkinElement(element).isCluster();
    }

    @Override
    public boolean hasRegularSubElements(int element) {
        return galerkinElement(element).getRegularSubElements() != null;
    }

    @Override
    public int getRegularSubElement(int element, int index) {
        return numberOf(galerkinElement(element).getRegularSubElements()[index]);
    }

    @Override
    public ColorRgb getRadiance(int element) {
        final GalerkinElement galerkin = galerkinElement(element);
        return galerkin.getRadiance() != null ? galerkin.getRadiance()[0].toColorRgb() : new ColorRgb(0.0, 0.0, 0.0);
    }

    @Override
    public Patch getPatch(int element) {
        final int faceIndex = galerkinElement(element).getFaceIndex();
        return faceIndex < 0 || scene == null ? null : scene.getFace(faceIndex);
    }

    @Override
    public int getVertices(int element, Vector3Dd[] points) {
        return galerkinElement(element).vertices(points);
    }

    @Override
    public Vector3Dd getMidPoint(int element) {
        return galerkinElement(element).midPoint();
    }

    @Override
    public AxisAlignedBoundingBox getClusterBounds(int element) {
        return galerkinElement(element).getClusterBounds();
    }

    @Override
    public ColorRgb getDisplayRadiance(int element) {
        final GalerkinElement galerkin = galerkinElement(element);
        ColorRgb radiance = new ColorRgb();
        if ( galerkin.getRadiance() != null ) {
            radiance = galerkin.getRadiance()[0].toColorRgb();
        }

        final GalerkinElement topLevelElement = topLevelElementOf(galerkin);
        if ( galerkinState.getUseAmbientRadiance() != 0 && topLevelElement != null ) {
            final ColorRgbCell rho = topLevelElement.getRd();
            final ColorRgb ambient = galerkinState.getAmbientRadiance();
            radiance = new ColorRgb(rho.getR() * ambient.getR() + radiance.getR(),
                                    rho.getG() * ambient.getG() + radiance.getG(),
                                    rho.getB() * ambient.getB() + radiance.getB());
        }
        return radiance;
    }

    @Override
    public ColorRgb getDisplayRadianceAt(int element, double u, double v) {
        final GalerkinElement galerkin = galerkinElement(element);
        ColorRgb radiance = GalerkinBasis.radianceAtPoint(galerkin, galerkin.getRadiance(), u, v);

        final GalerkinElement topLevelElement = topLevelElementOf(galerkin);
        if ( galerkinState.getUseAmbientRadiance() != 0 && topLevelElement != null ) {
            final ColorRgbCell reflectivity = topLevelElement.getRd();
            final ColorRgb ambientRadiance = galerkinState.getAmbientRadiance();
            final ColorRgb ambient = new ColorRgb(reflectivity.getR() * ambientRadiance.getR(),
                                                  reflectivity.getG() * ambientRadiance.getG(),
                                                  reflectivity.getB() * ambientRadiance.getB());
            radiance = radiance.add(ambient);
        }
        return radiance;
    }

    @Override
    public int getNumberOfLinks(int element) {
        return galerkinElement(element).getNumberOfInteractions();
    }

    @Override
    public RadianceHierarchyLink getLink(int element, int index) {
        final Interaction interaction = galerkinElement(element).getInteraction(index);
        if ( interaction == null ) {
            return new RadianceHierarchyLink();
        }
        return new RadianceHierarchyLink(
            interaction.getRow(),
            numberOf(interaction.getSourceElement()),
            numberOf(interaction.getReceiverElement()));
    }
}
