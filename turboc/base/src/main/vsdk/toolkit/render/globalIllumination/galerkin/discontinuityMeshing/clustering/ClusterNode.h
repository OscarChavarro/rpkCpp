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
    ClusterNode *parent;
    ArrayList<ClusterNode *> children;
    PatchMesh *mesh;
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
    const TriangleElement *samples[NUMBER_OF_SAMPLES];
    int numberOfSamples;
    BOOLEAN discontinuities;
    BOOLEAN sourcePolygons;

    ClusterNode(const ClusterNode &);
    ClusterNode &operator=(const ClusterNode &);
    void includePoint(const Vector3Dd &point);
    void includeBounds(const ClusterNode *child);
    static void leafRange(const TriangleElement *element, ColorRgb *minimum, ColorRgb *maximum, BOOLEAN *first);
    const TriangleElement *triangleAtArea(double offset) const;

  public:
    explicit ClusterNode(PatchMesh *inMesh = NULL);
    ~ClusterNode();
    void addChild(ClusterNode *child);
    void setId(int value);
    void finish();
    void updateRadiance();
    void pushReceived(const ColorRgb &incoming);
    int getId() const;
    ClusterNode *getParent() const;
    int getNumberOfChildren() const;
    ClusterNode *getChild(int index) const;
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
    const TriangleElement *getSample(int index) const;
};

#endif
