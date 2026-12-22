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

    static const GalerkinElement *galerkinElement(const RpkElement *element);
    const RpkElement *topLevelElementOf(const GalerkinElement *element) const;

    GalerkinHierarchyView(const GalerkinHierarchyView &);
    GalerkinHierarchyView &operator=(const GalerkinHierarchyView &);

  public:
    explicit GalerkinHierarchyView(const GalerkinState *inGalerkinState);

    const ToneMappingContext *getToneMapping() const final;
    const Patch *getPatch(const RpkElement *element) const final;
    int getVertices(const RpkElement *element, Vector3Dd *points) const final;
    Vector3Dd getMidPoint(const RpkElement *element) const final;
    AxisAlignedBoundingBox getClusterBounds(const RpkElement *element) const final;
    ColorRgb getDisplayRadiance(const RpkElement *element) const final;
    ColorRgb getDisplayRadianceAt(const RpkElement *element, double u, double v) const final;
    int getNumberOfLinks(const RpkElement *element) const final;
    RadianceHierarchyLink getLink(const RpkElement *element, int index) const final;
};

#endif
