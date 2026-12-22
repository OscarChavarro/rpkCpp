package vsdk.toolkit.scene;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.elements.RpkElement;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;

/**
Read-only view of the element hierarchy of a radiance method, for displays
and inspection tools that must not know the method. The radiance method that
creates the top-level elements of the faces gives this view (see
RadianceMethod.getHierarchyView), and the scene publishes it next to the
elements in its RadianceElementTable.

The hierarchy itself is navigated through RpkElement (regular sub-elements,
cluster flag); the view adds what only the method knows: the geometry of an
element, the radiance it displays and its links. Every element given to the
view must belong to the hierarchy of the method that gave it.
*/
public interface RadianceHierarchyView {
    /** Tone mapping the method displays its radiance with, or null before it is initialized */
    ToneMappingContext getToneMapping();

    /** The patch of a surface element, or null for a cluster element */
    Patch getPatch(RpkElement element);

    /**
    Vertices of the element in world coordinates: 3 or 4 for a surface element,
    the 8 corners of its bounding box for a cluster element. Returns the number
    of vertices written in points, which must hold 8
    */
    int getVertices(RpkElement element, Vector3Dd[] points);

    Vector3Dd getMidPoint(RpkElement element);

    /** Bounding box of the geometry of a cluster element */
    AxisAlignedBoundingBox getClusterBounds(RpkElement element);

    /** Radiance displayed for the whole element (its constant term, plus the ambient term if the method uses one) */
    ColorRgb getDisplayRadiance(RpkElement element);

    /** Radiance displayed at the (u, v) parameters of the element (plus the ambient term if the method uses one) */
    ColorRgb getDisplayRadianceAt(RpkElement element, double u, double v);

    /** Number of links kept with the element */
    int getNumberOfLinks(RpkElement element);

    /** Link at the index of the links kept with the element */
    RadianceHierarchyLink getLink(RpkElement element, int index);

    /**
    Constant radiance coefficient of the element, or null when the element
    has no radiance. Java adaptation: C++ tools read it as
    RpkElement::getRadiance()[0], but Java RpkElement does not declare the colour
    data (see RpkElement), so the view gives it
    */
    ColorRgb getRadiance(RpkElement element);
}
