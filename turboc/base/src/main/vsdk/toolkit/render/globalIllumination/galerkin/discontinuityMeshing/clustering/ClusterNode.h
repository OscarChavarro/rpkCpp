#ifndef __DISCONTINUITY_CLUSTER_NODE__
#define __DISCONTINUITY_CLUSTER_NODE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class PatchMesh;
class TriangleElement;

/** Solver-owned grouping node. Patch meshes and their triangles are borrowed. */
class ClusterNode {
  private:
    static const int NUMBER_OF_SAMPLES = 4;
    int id;
    /// ARENA: node that owns this one in its `children`; null at the root.
    ClusterNode *parentRef;
    /// OWN: elements deleted in `ClusterNode::~ClusterNode`.
    ArrayList<ClusterNode *> children;
    /// BORROW: patch mesh of the caller of the solver; must outlive this node; never deleted here.
    PatchMesh *meshRef;
    int firstFace;
    int lastFace;
    double area;
    Vector3Dd minimum;
    Vector3Dd maximum;
    BOOLEAN hasBounds;
    ColorRgb radiance;
    ColorRgb minimumRadiance;
    ColorRgb maximumRadiance;
    ColorRgb maximumReflectance;
    ColorRgb receivedRadiance;
    ColorRgb accumulatedReceived;
    /// ARENA: triangle elements of the patch meshes below this node; deleted with their patch mesh.
    const TriangleElement *samplesRef[NUMBER_OF_SAMPLES];
    int numberOfSamples;
    BOOLEAN discontinuities;
    BOOLEAN sourcePolygons;

    ClusterNode(const ClusterNode &);
    ClusterNode &operator=(const ClusterNode &);
    void includePoint(const Vector3Dd &point);
    /// BORROW: `childRef`: valid during the call; never deleted here.
    void includeBounds(const ClusterNode *childRef);
    /// BORROW: `elementRef`, `minimumRef`, `maximumRef`, `firstRef`: valid during the call; never
    /// deleted here.
    static void leafRange(const TriangleElement *elementRef, ColorRgb *minimumRef, ColorRgb *maximumRef, BOOLEAN *firstRef);
    /// ARENA (return): element of the tree of its `PatchMesh`; deleted with the patch mesh.
    const TriangleElement *triangleAtArea(double offset) const;

  public:
    /// BORROW: `inMeshRef`: kept in attribute `meshRef` (see its owner); never deleted here.
    explicit ClusterNode(PatchMesh *inMeshRef = NULL);
    ~ClusterNode();
    /// OWN: `child`: ownership passes to `children` of this node; deleted in the destructor.
    void addChild(ClusterNode *child);
    void setId(int value);
    void finish();
    void updateRadiance();
    void pushReceived(const ColorRgb &incoming);
    int getId() const;
    /// ARENA (return): node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    ClusterNode *getParent() const;
    int getNumberOfChildren() const;
    /// ARENA (return): node of the `ClusterHierarchy` of the solver; deleted with the hierarchy.
    ClusterNode *getChild(int index) const;
    /// BORROW (return): attribute `meshRef`; never deleted by the caller.
    PatchMesh *getMesh() const;
    int getFirstFace() const;
    int getLastFace() const;
    double getArea() const;
    BOOLEAN hasBoundingBox() const;
    const Vector3Dd &getMinimum() const;
    const Vector3Dd &getMaximum() const;
    const ColorRgb &getRadiance() const;
    const ColorRgb &getMinimumRadiance() const;
    const ColorRgb &getMaximumRadiance() const;
    const ColorRgb &getMaximumReflectance() const;
    const ColorRgb &getReceivedRadiance() const;
    const ColorRgb &getAccumulatedReceived() const;
    void setReceivedRadiance(const ColorRgb &value);
    int getNumberOfSamples() const;

    /**
    After the discontinuity location: records, for this node and its
    descendants, whether some descendant patch holds discontinuity segments
    and whether some descendant patch lies on a source polygon
    */
    void markDiscontinuities();
    BOOLEAN hasDiscontinuities() const;
    BOOLEAN containsSourcePolygon() const;
    /// ARENA (return): element of the tree of its `PatchMesh`; deleted with the patch mesh.
    const TriangleElement *getSample(int index) const;
};

#endif
