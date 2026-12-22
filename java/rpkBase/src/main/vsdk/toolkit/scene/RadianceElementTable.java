package vsdk.toolkit.scene;

import vsdk.toolkit.environment.geometry.elements.RpkElement;

/**
Top-level radiance element of every face of a scene, indexed by the dense face
index (Patch::getFaceIndex()). The current radiance method creates one element
per face when it is selected (Radiance::setRadianceMethod) and destroys them
when it is replaced; the slots are null otherwise. The table only binds faces
to elements: the elements' contents are the solver's state, which displays and
tools read through the hierarchy view the method publishes with its elements
(null when the method gives none). Owned by the scene; the elements and the
view are owned by the radiance method that created them.
*/
public class RadianceElementTable {
    private final RpkElement[] elements;
    private final int numberOfFaces;
    private RadianceHierarchyView hierarchyView;

    public RadianceElementTable(int inNumberOfFaces) {
        numberOfFaces = inNumberOfFaces;
        elements = new RpkElement[numberOfFaces > 0 ? numberOfFaces : 1];
        hierarchyView = null;
    }

    public int getNumberOfFaces() {
        return numberOfFaces;
    }

    public RpkElement get(int faceIndex) {
        return elements[faceIndex];
    }

    public void set(int faceIndex, RpkElement element) {
        elements[faceIndex] = element;
    }

    public RadianceHierarchyView getHierarchyView() {
        return hierarchyView;
    }

    public void setHierarchyView(RadianceHierarchyView view) {
        hierarchyView = view;
    }
}
