#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/galerkin/GalerkinHierarchyView.h"

GalerkinHierarchyView::GalerkinHierarchyView(const GalerkinState *inGalerkinState):
    galerkinState(inGalerkinState),
    scene(),
    toneMapping()
{
}

void
GalerkinHierarchyView::setScene(const Scene *inScene) {
    scene = inScene;
}

void
GalerkinHierarchyView::setToneMapping(const ToneMappingContext *inToneMapping) {
    toneMapping = inToneMapping;
}

const GalerkinElement *
GalerkinHierarchyView::galerkinElement(const int element) const {
    return galerkinState->getElements()->getElement(element);
}

int
GalerkinHierarchyView::numberOf(const GalerkinElement *element) {
    return element == nullptr ? -1 : element->getNumber();
}

/**
Top-level element of the patch of a surface element (whose reflectance the
ambient term uses), or nullptr for a cluster element or an unbound patch
*/
const GalerkinElement *
GalerkinHierarchyView::topLevelElementOf(const GalerkinElement *element) const {
    return element->getFaceIndex() < 0 ? nullptr : galerkinState->topLevelElementOrNull(element->getFaceIndex());
}

const ToneMappingContext *
GalerkinHierarchyView::getToneMapping() const {
    return toneMapping;
}

int
GalerkinHierarchyView::getTopLevelElement(const Patch *patch) const {
    return patch == nullptr ? -1 : numberOf(galerkinState->topLevelElementOrNull(patch->getFaceIndex()));
}

int
GalerkinHierarchyView::getElementId(const int element) const {
    return galerkinElement(element)->getId();
}

bool
GalerkinHierarchyView::isCluster(const int element) const {
    return galerkinElement(element)->isCluster();
}

bool
GalerkinHierarchyView::hasRegularSubElements(const int element) const {
    return galerkinElement(element)->getRegularSubElements() != nullptr;
}

int
GalerkinHierarchyView::getRegularSubElement(const int element, const int index) const {
    return numberOf(galerkinElement(element)->getRegularSubElements()[index]);
}

ColorRgb
GalerkinHierarchyView::getRadiance(const int element) const {
    const GalerkinElement *galerkin = galerkinElement(element);
    return galerkin->getRadiance() != nullptr ? galerkin->getRadiance()[0] : ColorRgb(0.0, 0.0, 0.0);
}

const Patch *
GalerkinHierarchyView::getPatch(const int element) const {
    const int faceIndex = galerkinElement(element)->getFaceIndex();
    return faceIndex < 0 || scene == nullptr ? nullptr : scene->getFace(faceIndex);
}

int
GalerkinHierarchyView::getVertices(const int element, Vector3Dd *points) const {
    return galerkinElement(element)->vertices(points);
}

Vector3Dd
GalerkinHierarchyView::getMidPoint(const int element) const {
    return galerkinElement(element)->midPoint();
}

AxisAlignedBoundingBox
GalerkinHierarchyView::getClusterBounds(const int element) const {
    return galerkinElement(element)->getClusterBounds();
}

ColorRgb
GalerkinHierarchyView::getDisplayRadiance(const int element) const {
    const GalerkinElement *galerkin = galerkinElement(element);
    ColorRgb radiance{};
    if ( galerkin->getRadiance() != nullptr ) {
        radiance = galerkin->getRadiance()[0];
    }

    const GalerkinElement *topLevelElement = topLevelElementOf(galerkin);
    if ( galerkinState->getUseAmbientRadiance() && topLevelElement != nullptr ) {
        const ColorRgb &rho = topLevelElement->getRd();
        const ColorRgb &ambient = galerkinState->getAmbientRadiance();
        radiance = ColorRgb(rho.getR() * ambient.getR() + radiance.getR(),
                            rho.getG() * ambient.getG() + radiance.getG(),
                            rho.getB() * ambient.getB() + radiance.getB());
    }
    return radiance;
}

ColorRgb
GalerkinHierarchyView::getDisplayRadianceAt(const int element, const double u, const double v) const {
    const GalerkinElement *galerkin = galerkinElement(element);
    ColorRgb radiance = GalerkinBasis::radianceAtPoint(galerkin, galerkin->getRadiance(), u, v);

    const GalerkinElement *topLevelElement = topLevelElementOf(galerkin);
    if ( galerkinState->getUseAmbientRadiance() && topLevelElement != nullptr ) {
        const ColorRgb &reflectivity = topLevelElement->getRd();
        const ColorRgb &ambientRadiance = galerkinState->getAmbientRadiance();
        const ColorRgb ambient(reflectivity.getR() * ambientRadiance.getR(),
                               reflectivity.getG() * ambientRadiance.getG(),
                               reflectivity.getB() * ambientRadiance.getB());
        radiance = radiance.add(ambient);
    }
    return radiance;
}

int
GalerkinHierarchyView::getNumberOfLinks(const int element) const {
    return galerkinElement(element)->getNumberOfInteractions();
}

RadianceHierarchyLink
GalerkinHierarchyView::getLink(const int element, const int index) const {
    const Interaction *interaction = galerkinElement(element)->getInteraction(index);
    if ( interaction == nullptr ) {
        return RadianceHierarchyLink();
    }
    return RadianceHierarchyLink(
        interaction->getRow(),
        numberOf(interaction->getSourceElement()),
        numberOf(interaction->getReceiverElement()));
}
