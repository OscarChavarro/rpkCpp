#ifndef __RADIANCE_HIERARCHY_VIEW__
#define __RADIANCE_HIERARCHY_VIEW__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/RadianceHierarchyLink.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
Read-only view of the element hierarchy of a radiance method, for displays
and inspection tools that must not know the method. The radiance method that
creates the top-level elements of the faces gives this view (see
RadianceMethod::getHierarchyView), and the scene publishes it next to the
elements in its RadianceElementTable.

Elements are known by their number in the hierarchy of the method (-1 for
no element), so the displays do not know the element classes of the method:
the view gives the top-level element of a patch, the regular sub-elements of
an element, the geometry of an element, the radiance it displays and its
links. Every element number given to the view must belong to the hierarchy
of the method that gave it.
*/
class RadianceHierarchyView {
  public:
    virtual ~RadianceHierarchyView();

    /** Tone mapping the method displays its radiance with, or nullptr before it is initialized */
    virtual const ToneMappingContext *getToneMapping() const = 0;

    /** The top-level element of the patch, or -1 when the patch has none */
    virtual int getTopLevelElement(const Patch *patch) const = 0;
    /** The unique id of the element, from 1 */
    virtual int getElementId(int element) const = 0;
    virtual bool isCluster(int element) const = 0;
    /** Whether the element is subdivided in four regular sub-elements */
    virtual bool hasRegularSubElements(int element) const = 0;
    /** The regular sub-element of the index, 0 to 3, of a subdivided element */
    virtual int getRegularSubElement(int element, int index) const = 0;
    /** The constant term of the radiance of the element, without the ambient term */
    virtual ColorRgb getRadiance(int element) const = 0;
    /** The patch of a surface element, or nullptr for a cluster element */
    virtual const Patch *getPatch(int element) const = 0;

    /**
    Vertices of the element in world coordinates: 3 or 4 for a surface element,
    the 8 corners of its bounding box for a cluster element. Returns the number
    of vertices written in points, which must hold 8
    */
    virtual int getVertices(int element, Vector3Dd *points) const = 0;

    virtual Vector3Dd getMidPoint(int element) const = 0;

    /** Bounding box of the geometry of a cluster element */
    virtual AxisAlignedBoundingBox getClusterBounds(int element) const = 0;

    /** Radiance displayed for the whole element (its constant term, plus the ambient term if the method uses one) */
    virtual ColorRgb getDisplayRadiance(int element) const = 0;

    /** Radiance displayed at the (u, v) parameters of the element (plus the ambient term if the method uses one) */
    virtual ColorRgb getDisplayRadianceAt(int element, double u, double v) const = 0;

    /** Number of links kept with the element */
    virtual int getNumberOfLinks(int element) const = 0;

    /** Link at the index of the links kept with the element */
    virtual RadianceHierarchyLink getLink(int element, int index) const = 0;
};

inline
RadianceHierarchyView::~RadianceHierarchyView() {
}

#endif
