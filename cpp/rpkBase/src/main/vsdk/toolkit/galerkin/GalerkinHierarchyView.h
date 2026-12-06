#ifndef __GALERKIN_HIERARCHY_VIEW__
#define __GALERKIN_HIERARCHY_VIEW__

#include "vsdk/toolkit/scene/RadianceHierarchyView.h"

class GalerkinElement;
class GalerkinState;

/**
Read-only view of the Galerkin element hierarchy of a solve (see
RadianceHierarchyView): the elements given to it are GalerkinElements of the
state, and the links are the interactions kept with them
*/
class GalerkinHierarchyView final : public RadianceHierarchyView {
  private:
    const GalerkinState *galerkinState;

    static const GalerkinElement *galerkinElement(const Element *element);
    const Element *topLevelElementOf(const GalerkinElement *element) const;

    // Not copyable: declared, not defined
    GalerkinHierarchyView(const GalerkinHierarchyView &);
    GalerkinHierarchyView &operator=(const GalerkinHierarchyView &);

  public:
    explicit GalerkinHierarchyView(const GalerkinState *inGalerkinState);

    const ToneMappingContext *getToneMapping() const final;
    const Patch *getPatch(const Element *element) const final;
    int getVertices(const Element *element, Vector3Dd *points) const final;
    Vector3Dd getMidPoint(const Element *element) const final;
    AxisAlignedBoundingBox getClusterBounds(const Element *element) const final;
    ColorRgb getDisplayRadiance(const Element *element) const final;
    ColorRgb getDisplayRadianceAt(const Element *element, double u, double v) const final;
    int getNumberOfLinks(const Element *element) const final;
    RadianceHierarchyLink getLink(const Element *element, int index) const final;
};

#endif
