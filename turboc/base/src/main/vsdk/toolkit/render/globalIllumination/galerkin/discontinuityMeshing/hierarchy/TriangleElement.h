#ifndef __TRIANGLE_ELEMENT__
#define __TRIANGLE_ELEMENT__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"

class PatchMesh;
class TriangleLink;

/**
A triangle of the element tree of one patch, with a constant radiance
(constant basis, decision 8 of doc/discontinuityMeshing.md). Its vertices
are kept in the frame of the patch (PatchFrame) and in space. It owns its
children (2 or 3, or none for a leaf) and the links that have it as their
receiver. It keeps the discontinuity segments of its patch that cross its
interior, clipped to it: they decide where it is split, and an element
without the segments of a source lies in one shadow region of that source.
*/
class TriangleElement {
  private:
    static const int MAXIMUM_CHILDREN = 3;

    int id;
    PatchMesh *mesh;
    TriangleElement *parent;
    TriangleElement *children[MAXIMUM_CHILDREN];
    int numberOfChildren;
    Vector2Dd planeVertex[3];
    Vector3Dd spaceVertex[3];
    double area;
    ColorRgb radiance;
    ColorRgb receivedRadiance;
    ColorRgb clusterReceived;
    BOOLEAN splitRequested; // Written only by the serial split phase
    ArrayList<DiscontinuitySegment> segments;
    ArrayList<TriangleLink *> links; // Owned; this element is their receiver

    // Not copyable: declared, not defined
    TriangleElement(const TriangleElement &);
    TriangleElement &operator=(const TriangleElement &);

  public:
    /**
    @param inId unique id of the element in the solve
    @param inMesh the patch the element lies on
    @param inParent null for a root element
    @param a, b, c the vertices in the frame of the patch, counter clockwise
    */
    TriangleElement(
        int inId,
        PatchMesh *inMesh,
        TriangleElement *inParent,
        const Vector2Dd &a,
        const Vector2Dd &b,
        const Vector2Dd &c);
    ~TriangleElement();

    int getId() const;
    PatchMesh *getMesh() const;
    TriangleElement *getParent() const;
    BOOLEAN isLeaf() const;
    int getNumberOfChildren() const;
    TriangleElement *getChild(int index) const;

    /** Gives the element its children, once. They become owned by it */
    void setChildren(TriangleElement *const newChildren[], int count);

    const Vector2Dd &getPlaneVertex(int index) const;
    const Vector3Dd &getSpaceVertex(int index) const;
    double getArea() const;

    /** Point in space of the coordinates (u, v) of the standard triangle: a + u (b - a) + v (c - a) */
    Vector3Dd spacePointAt(double u, double v) const;

    /** Whether the point of the frame of the patch lies in the closed triangle, up to tolerance */
    BOOLEAN contains(const Vector2Dd &point, double tolerance) const;

    /** The leaf containing the point of the frame of the patch, or null when the point is outside */
    const TriangleElement *leafAt(const Vector2Dd &point, double tolerance) const;

    const ColorRgb &getRadiance() const;
    void setRadiance(const ColorRgb &value);
    const ColorRgb &getReceivedRadiance() const;
    void setReceivedRadiance(const ColorRgb &value);
    const ColorRgb &getClusterReceived() const;
    void setClusterReceived(const ColorRgb &value);

    Vector2Dd getPlaneCentroid() const;

    int getNumberOfSegments() const;
    const DiscontinuitySegment &getSegment(int i) const;

    /** Whether some of its segments come from the source polygon */
    BOOLEAN hasSegmentsOf(int source) const;

    /**
    Whether it holds segments that bound the light of the source polygon
    (a negative index: a patch on no source polygon): its own VE and EV
    segments, and the contact lines (D0), which bound the light of any source
    */
    BOOLEAN hasRelevantSegments(int source) const;

    /**
    Keeps the segments that cross the interior of the element, clipped to it
    (the ones on its boundary are dropped)
    */
    void setSegments(const ArrayList<DiscontinuitySegment> &candidates, double tolerance);

    BOOLEAN isSplitRequested() const;
    void setSplitRequested(BOOLEAN value);

    int getNumberOfLinks() const;
    TriangleLink *getLink(int index) const;
    void addLink(TriangleLink *link);

    /** Removes the links from the list without destroying them: the caller takes them */
    void releaseLinks(ArrayList<TriangleLink *> *taken);
};

#endif
