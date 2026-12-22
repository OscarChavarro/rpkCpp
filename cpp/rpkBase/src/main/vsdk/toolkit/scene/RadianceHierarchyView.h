#ifndef __RADIANCE_HIERARCHY_VIEW__
#define __RADIANCE_HIERARCHY_VIEW__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkElement.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/RadianceHierarchyLink.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Read-only view of the element hierarchy of a radiance method, for displays
and inspection tools that must not know the method. The radiance method that
creates the top-level elements of the faces gives this view (see
RadianceMethod::getHierarchyView), and the scene publishes it next to the
elements in its RadianceElementTable.

The hierarchy itself is navigated through RpkElement (regular sub-elements,
cluster flag, radiance coefficients, reflectance); the view adds what only
the method knows: the geometry of an element, the radiance it displays and
its links. Every element given to the view must belong to the hierarchy of
the method that gave it.
*/
class RadianceHierarchyView {
  public:
    virtual ~RadianceHierarchyView();

    /** Tone mapping the method displays its radiance with, or nullptr before it is initialized */
    virtual const ToneMappingContext *getToneMapping() const = 0;

    /** The patch of a surface element, or nullptr for a cluster element */
    virtual const Patch *getPatch(const RpkElement *element) const = 0;

    /**
    Vertices of the element in world coordinates: 3 or 4 for a surface element,
    the 8 corners of its bounding box for a cluster element. Returns the number
    of vertices written in points, which must hold 8
    */
    virtual int getVertices(const RpkElement *element, Vector3Dd *points) const = 0;

    virtual Vector3Dd getMidPoint(const RpkElement *element) const = 0;

    /** Bounding box of the geometry of a cluster element */
    virtual AxisAlignedBoundingBox getClusterBounds(const RpkElement *element) const = 0;

    /** Radiance displayed for the whole element (its constant term, plus the ambient term if the method uses one) */
    virtual ColorRgb getDisplayRadiance(const RpkElement *element) const = 0;

    /** Radiance displayed at the (u, v) parameters of the element (plus the ambient term if the method uses one) */
    virtual ColorRgb getDisplayRadianceAt(const RpkElement *element, double u, double v) const = 0;

    /** Number of links kept with the element */
    virtual int getNumberOfLinks(const RpkElement *element) const = 0;

    /** Link at the index of the links kept with the element */
    virtual RadianceHierarchyLink getLink(const RpkElement *element, int index) const = 0;
};

inline
RadianceHierarchyView::~RadianceHierarchyView() {
}

#endif
