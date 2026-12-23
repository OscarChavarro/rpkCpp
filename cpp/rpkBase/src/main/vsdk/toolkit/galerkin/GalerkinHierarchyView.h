#ifndef __GALERKIN_HIERARCHY_VIEW__
#define __GALERKIN_HIERARCHY_VIEW__

#include "vsdk/toolkit/scene/RadianceHierarchyView.h"

class GalerkinElement;
class GalerkinState;
class Scene;

/**
Read-only view of the Galerkin element hierarchy of a solve (see
RadianceHierarchyView): the element numbers given to it are the numbers of
GalerkinElements in the GalerkinElementTable of the state, and the links are
the interactions kept with them
*/
class GalerkinHierarchyView final : public RadianceHierarchyView {
  private:
    const GalerkinState *galerkinState;
    const Scene *scene; // Not owned; the scene whose faces the solve sees
    const ToneMappingContext *toneMapping; // Not owned; the one of the solve

    const GalerkinElement *galerkinElement(int element) const;
    static int numberOf(const GalerkinElement *element);
    const GalerkinElement *topLevelElementOf(const GalerkinElement *element) const;

    GalerkinHierarchyView(const GalerkinHierarchyView &);
    GalerkinHierarchyView &operator=(const GalerkinHierarchyView &);

  public:
    explicit GalerkinHierarchyView(const GalerkinState *inGalerkinState);
    void setScene(const Scene *inScene);
    void setToneMapping(const ToneMappingContext *inToneMapping);

    const ToneMappingContext *getToneMapping() const final;
    int getTopLevelElement(const Patch *patch) const final;
    int getElementId(int element) const final;
    bool isCluster(int element) const final;
    bool hasRegularSubElements(int element) const final;
    int getRegularSubElement(int element, int index) const final;
    ColorRgb getRadiance(int element) const final;
    const Patch *getPatch(int element) const final;
    int getVertices(int element, Vector3Dd *points) const final;
    Vector3Dd getMidPoint(int element) const final;
    AxisAlignedBoundingBox getClusterBounds(int element) const final;
    ColorRgb getDisplayRadiance(int element) const final;
    ColorRgb getDisplayRadianceAt(int element, double u, double v) const final;
    int getNumberOfLinks(int element) const final;
    RadianceHierarchyLink getLink(int element, int index) const final;
};

#endif
