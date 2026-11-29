package vsdk.toolkit.environment.geometry.elements;

import java.util.ArrayList;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.material.RendererConfiguration;
import vsdk.toolkit.common.linealAlgebra.Matrix2x2;

/**
The data common to the element types of the radiance methods. Java deviation
from C++: the colour data (Ed, Rd and the radiance coefficient arrays) is not
declared here. C++ Element declares it with virtual accessors that
GalerkinElement overrides with views of its element table; in Java the
Galerkin views are ColorRgbCell objects (VITRAL's ColorRgb is final and
immutable), and Java cannot override a method with a non-covariant return
type, so StochasticRadiosityElement keeps its ColorRgb data and accessors and
GalerkinElement has its own of the same names.
*/
public class Element {
    public interface ElementTraversalCallback {
        void apply(Element element);
    }

    public interface ElementRenderTraversalCallback {
        void apply(Element element, RendererConfiguration renderOptions);
    }

    private int id; // Unique ID number for the element
    private double area; // Area of all surfaces contained in the element
    private int className;
    private int flags;

    private Element parent; // Parent element in a hierarchy, or null pointer if there is no parent
    private Element[] regularSubElements; // For surface elements with regular quadtree subdivision
    // A null pointer if there are no regular sub-elements (child element in hierarchy), or a 4-sized
    // array containing with sub-elements. Note both triangles and quads are subdivided in 4.
    private ArrayList<Element> irregularSubElements; // Hierarchy of clusters
    // Relates surface element (u, v) coordinates to patch (u, v) coordinates,
    // if non-null, transforms (u, v) coordinates on a sub-element to the (u, v) coordinates
    // of the same point on the parent surface element. It is null if the element is a
    // toplevel element for a patch or a cluster element. If non-null it is a sub-element on a patch
    private Matrix2x2 transformToParent;

    public Element() {
        id = 0;
        area = 0.0;
        className = 0;
        flags = 0x00;

        parent = null;
        regularSubElements = null;
        irregularSubElements = null;
        transformToParent = null;
    }

    public int getId() {
        return id;
    }

    public void setId(int value) {
        id = value;
    }

    public double getArea() {
        return area;
    }

    public void setArea(double value) {
        area = value;
    }

    public int getClassName() {
        return className;
    }

    public void setClassName(int value) {
        className = value;
    }

    public int getFlags() {
        return flags;
    }

    public void setFlags(int value) {
        flags = value;
    }

    public Element getParent() {
        return parent;
    }

    public void setParent(Element value) {
        parent = value;
    }

    public Element[] getRegularSubElements() {
        return regularSubElements;
    }

    public void setRegularSubElements(Element[] value) {
        regularSubElements = value;
    }

    public ArrayList<Element> getIrregularSubElements() {
        return irregularSubElements;
    }

    public void setIrregularSubElements(ArrayList<Element> value) {
        irregularSubElements = value;
    }

    public Matrix2x2 getTransformToParent() {
        return transformToParent;
    }

    public void setTransformToParent(Matrix2x2 value) {
        transformToParent = value;
    }

    public boolean isCluster() {
        return (getFlags() & ElementFlags.IS_CLUSTER_MASK) != 0;
    }

    /**
    Computes the transform relating a surface element to the toplevel element
    in the patch hierarchy by concatenating the up-transforms of the element
    and all parent elements. If the element is a toplevel element,
    null is returned (no transform is necessary to transform positions on the
    element to the corresponding point on the toplevel element). In the other
    case, the composed transform is returned.
    */
    public Matrix2x2 topTransform() {
        // Top level element: no transform necessary to transform to top
        if (transformToParent == null) {
            return null;
        }

        Element window = this;
        Matrix2x2 transform = window.transformToParent;

        do {
            window = window.parent;
            if (window != null && window.transformToParent != null) {
                transform = window.transformToParent.multiply(transform);
            }
        } while (window != null && window.transformToParent != null);

        return transform;
    }

    /**
    Call traversalCallbackFunction for each leaf element of element.
    */
    public void traverseAllLeafElements(ElementTraversalCallback traversalCallbackFunction) {
        for (int i = 0; irregularSubElements != null && i < irregularSubElements.size(); i++) {
            irregularSubElements.get(i).traverseAllLeafElements(traversalCallbackFunction);
        }

        if (regularSubElements != null) {
            for (int i = 0; i < 4; i++) {
                regularSubElements[i].traverseAllLeafElements(traversalCallbackFunction);
            }
        }

        if (irregularSubElements == null && regularSubElements == null) {
            traversalCallbackFunction.apply(this);
        }
    }

    public void traverseClusterLeafElements(ElementTraversalCallback traversalCallbackFunction) {
        if (isCluster()) {
            for (int i = 0; irregularSubElements != null && i < irregularSubElements.size(); i++) {
                if (irregularSubElements.get(i) != null) {
                    irregularSubElements.get(i).traverseClusterLeafElements(traversalCallbackFunction);
                }
            }
        }
        else if (regularSubElements != null) {
            for (int i = 0; i < 4; i++) {
                if (regularSubElements[i] != null) {
                    regularSubElements[i].traverseClusterLeafElements(traversalCallbackFunction);
                }
            }
        }
        else {
            traversalCallbackFunction.apply(this);
        }
    }

    public void traverseQuadTreeLeafs(ElementRenderTraversalCallback traversalCallbackFunction, RendererConfiguration renderOptions) {
        if (regularSubElements == null) {
            // Trivial case
            traversalCallbackFunction.apply(this, renderOptions);
        }
        else {
            // Recursive case
            for (int i = 0; i < 4; i++) {
                regularSubElements[i].traverseQuadTreeLeafs(traversalCallbackFunction, renderOptions);
            }
        }
    }

    /**
    Returns true if elem is a leaf element.
    */
    public boolean isLeaf() {
        return regularSubElements == null && (irregularSubElements == null || irregularSubElements.size() == 0);
    }

    public Element childContainingElement(Element descendant) {
        while (descendant != null && descendant.parent != this) {
            descendant = descendant.parent;
        }
        if (descendant == null) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "Element::childContainingElement", "descendant is not a descendant of parent");
        }
        return descendant;
    }

    /**
    Returns true if there are children elements and false if top is null or a leaf element.
    */
    public boolean traverseAllChildren(ElementTraversalCallback traversalCallbackFunction) {
        if (isCluster()) {
            for (int i = 0; irregularSubElements != null && i < irregularSubElements.size(); i++) {
                if (irregularSubElements != null) {
                    traversalCallbackFunction.apply(irregularSubElements.get(i));
                }
            }
            return true;
        }
        else if (regularSubElements != null) {
            for (int i = 0; i < 4; i++) {
                if (regularSubElements[i] != null) {
                    traversalCallbackFunction.apply(regularSubElements[i]);
                }
            }
            return true;
        }
        else {
            // Leaf element
            return false;
        }
    }
}
