package vsdk.toolkit.scene;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

/**
Read-only view of the element hierarchy of a radiance method, for displays
and inspection tools that must not know the method. The radiance method that
creates the top-level elements of the faces gives this view (see
RadianceMethod.getHierarchyView), and the scene publishes it next to the
elements in its RadianceElementTable.

Elements are known by their number in the hierarchy of the method (-1 for
no element), so the displays do not know the element classes of the method:
the view gives the top-level element of a patch, the regular sub-elements of
an element, the geometry of an element, the radiance it displays and its
links. Every element number given to the view must belong to the hierarchy
of the method that gave it.
*/
public interface RadianceHierarchyView {
    /** Tone mapping the method displays its radiance with, or null before it is initialized */
    ToneMappingContext getToneMapping();

    /** The top-level element of the patch, or -1 when the patch has none */
    int getTopLevelElement(Patch patch);

    /** The unique id of the element, from 1 */
    int getElementId(int element);

    boolean isCluster(int element);

    /** Whether the element is subdivided in four regular sub-elements */
    boolean hasRegularSubElements(int element);

    /** The regular sub-element of the index, 0 to 3, of a subdivided element */
    int getRegularSubElement(int element, int index);

    /** The constant term of the radiance of the element, without the ambient term */
    ColorRgb getRadiance(int element);

    /** The patch of a surface element, or null for a cluster element */
    Patch getPatch(int element);

    /**
    Vertices of the element in world coordinates: 3 or 4 for a surface element,
    the 8 corners of its bounding box for a cluster element. Returns the number
    of vertices written in points, which must hold 8
    */
    int getVertices(int element, Vector3Dd[] points);

    Vector3Dd getMidPoint(int element);

    /** Bounding box of the geometry of a cluster element */
    AxisAlignedBoundingBox getClusterBounds(int element);

    /** Radiance displayed for the whole element (its constant term, plus the ambient term if the method uses one) */
    ColorRgb getDisplayRadiance(int element);

    /** Radiance displayed at the (u, v) parameters of the element (plus the ambient term if the method uses one) */
    ColorRgb getDisplayRadianceAt(int element, double u, double v);

    /** Number of links kept with the element */
    int getNumberOfLinks(int element);

    /** Link at the index of the links kept with the element */
    RadianceHierarchyLink getLink(int element, int index);
}
