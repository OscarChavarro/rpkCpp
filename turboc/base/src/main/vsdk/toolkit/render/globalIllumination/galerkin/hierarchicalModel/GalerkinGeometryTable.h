#ifndef __GALERKIN_GEOMETRY_TABLE__
#define __GALERKIN_GEOMETRY_TABLE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind.h"

/**
The geometry hierarchies of a Galerkin solve, as plain data: a table of nodes,
each one either an aggregate of other nodes (its children) or a primitive
holding a list of faces (face indices of the GalerkinFaceTable), see
GalerkinGeometryNodeKind. Every node has a bounding box, when it is bounded,
and the interval of the face indices below it (first > last when empty).

Two forests are described:
- the cluster hierarchy, whose root (getClusterRoot) gives the cluster
  elements of the solve and whose top-level nodes (the children of the root,
  or the root itself when it is a primitive) are the occluder candidates of a
  visibility test against the whole scene (getClusterWorld)
- the scene hierarchy (getSceneWorld), the geometries as the scene was
  modelled, whose primitives give the faces in modelling order to the
  initial linking without clusters

The caller fills the table before the solve (addNode, then setItems once per
node) and empties it after (clear); the solver only reads it.
*/
class GalerkinGeometryTable {
  private:
    ArrayList<GalerkinGeometryNodeKind> kind;
    ArrayList<char> bounded;
    ArrayList<AxisAlignedBoundingBox> bounds;
    ArrayList<int> firstFace;
    ArrayList<int> lastFace;
    ArrayList<int> firstItem; // Of the node in items
    ArrayList<int> numberOfItems;
    ArrayList<int> items; // Children (aggregate) or faces (primitive) of every node, contiguous per node
    ArrayList<int> clusterWorld;
    ArrayList<int> sceneWorld;
    int clusterRoot;

    // Not copyable: declared, not defined
    GalerkinGeometryTable(const GalerkinGeometryTable &);
    GalerkinGeometryTable &operator=(const GalerkinGeometryTable &);

  public:
    GalerkinGeometryTable();
    ~GalerkinGeometryTable();

    /** Adds a node without items and returns its index */
    int addNode(GalerkinGeometryNodeKind inKind, BOOLEAN inBounded, const AxisAlignedBoundingBox &inBounds, int inFirstFace, int inLastFace);
    /** Sets the children (aggregate) or faces (primitive) of a node, once */
    void setItems(int node, const ArrayList<int> &nodeItems);
    void setClusterRoot(int node);
    void addToSceneWorld(int node);
    /** Removes every node */
    void clear();

    int getNumberOfNodes() const;
    GalerkinGeometryNodeKind getKind(int node) const;
    BOOLEAN isAggregate(int node) const;
    BOOLEAN isBounded(int node) const;
    const AxisAlignedBoundingBox &getBounds(int node) const;
    int getFirstFace(int node) const;
    int getLastFace(int node) const;
    int getNumberOfItems(int node) const;
    /** The k-th child (aggregate) or face (primitive) of the node */
    int getItem(int node, int k) const;
    /** The root of the cluster hierarchy, or -1 */
    int getClusterRoot() const;
    /** The top-level nodes of the cluster hierarchy */
    const ArrayList<int> &getClusterWorld() const;
    /** The top-level nodes of the scene hierarchy */
    const ArrayList<int> &getSceneWorld() const;
};

#endif
