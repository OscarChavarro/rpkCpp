#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/galerkin/GalerkinHierarchyView.h"

GalerkinHierarchyView::GalerkinHierarchyView(const GalerkinState *inGalerkinState):
    galerkinState(inGalerkinState)
{
}

const GalerkinElement *
GalerkinHierarchyView::galerkinElement(const RpkElement *element) {
    return static_cast<const GalerkinElement *>(element);
}

/**
Top-level element of the patch of a surface element (whose reflectance the
ambient term uses), or nullptr for a cluster element or an unbound patch
*/
const RpkElement *
GalerkinHierarchyView::topLevelElementOf(const GalerkinElement *element) const {
    return element->getPatch() == nullptr ? nullptr : galerkinState->boundElement(element->getPatch());
}

const ToneMappingContext *
GalerkinHierarchyView::getToneMapping() const {
    return galerkinState->toneMapOptions;
}

const Patch *
GalerkinHierarchyView::getPatch(const RpkElement *element) const {
    return galerkinElement(element)->getPatch();
}

int
GalerkinHierarchyView::getVertices(const RpkElement *element, Vector3Dd *points) const {
    return galerkinElement(element)->vertices(points);
}

Vector3Dd
GalerkinHierarchyView::getMidPoint(const RpkElement *element) const {
    return galerkinElement(element)->midPoint();
}

AxisAlignedBoundingBox
GalerkinHierarchyView::getClusterBounds(const RpkElement *element) const {
    return galerkinElement(element)->getGeometry()->getBoundingBox();
}

ColorRgb
GalerkinHierarchyView::getDisplayRadiance(const RpkElement *element) const {
    const GalerkinElement *galerkin = galerkinElement(element);
    ColorRgb radiance{};
    if ( galerkin->getRadiance() != nullptr ) {
        radiance = galerkin->getRadiance()[0];
    }

    const RpkElement *topLevelElement = topLevelElementOf(galerkin);
    if ( galerkinState->useAmbientRadiance && topLevelElement != nullptr ) {
        const ColorRgb &rho = topLevelElement->getRd();
        const ColorRgb &ambient = galerkinState->ambientRadiance;
        radiance = ColorRgb(rho.getR() * ambient.getR() + radiance.getR(),
                            rho.getG() * ambient.getG() + radiance.getG(),
                            rho.getB() * ambient.getB() + radiance.getB());
    }
    return radiance;
}

ColorRgb
GalerkinHierarchyView::getDisplayRadianceAt(const RpkElement *element, const double u, const double v) const {
    const GalerkinElement *galerkin = galerkinElement(element);
    ColorRgb radiance = GalerkinBasis::radianceAtPoint(galerkin, galerkin->getRadiance(), u, v);

    const RpkElement *topLevelElement = topLevelElementOf(galerkin);
    if ( galerkinState->useAmbientRadiance && topLevelElement != nullptr ) {
        const ColorRgb &reflectivity = topLevelElement->getRd();
        const ColorRgb &ambientRadiance = galerkinState->ambientRadiance;
        const ColorRgb ambient(reflectivity.getR() * ambientRadiance.getR(),
                               reflectivity.getG() * ambientRadiance.getG(),
                               reflectivity.getB() * ambientRadiance.getB());
        radiance = radiance.add(ambient);
    }
    return radiance;
}

int
GalerkinHierarchyView::getNumberOfLinks(const RpkElement *element) const {
    return galerkinElement(element)->getNumberOfInteractions();
}

RadianceHierarchyLink
GalerkinHierarchyView::getLink(const RpkElement *element, const int index) const {
    const Interaction *interaction = galerkinElement(element)->getInteraction(index);
    if ( interaction == nullptr ) {
        return RadianceHierarchyLink();
    }
    return RadianceHierarchyLink(
        interaction->getRow(),
        interaction->getSourceElement(),
        interaction->getReceiverElement());
}
