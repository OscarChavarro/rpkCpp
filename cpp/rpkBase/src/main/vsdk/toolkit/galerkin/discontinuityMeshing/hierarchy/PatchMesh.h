#ifndef __PATCH_MESH__
#define __PATCH_MESH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"

/**
The element trees of one patch: its frame, its outline in the frame
(counter clockwise), its diffuse reflectance and self-emitted radiance, one
root triangle (triangle patch) or two (quadrilateral patch, split along its
shorter diagonal), its source level and source polygon, and its
discontinuities. Owns the roots and the discontinuities. The source data and
the discontinuities are set before the solve, each by the task that owns
the patch.
*/
class LocalMesh;
class ClusterNode;

class PatchMesh {
  private:
    static constexpr int MAXIMUM_ROOTS = 2;
    static constexpr double RELATIVE_TOLERANCE = 1.0e-7;

    Patch *patch;
    int index;
    PatchFrame frame;
    ColorRgb reflectance;
    ColorRgb selfEmittedRadiance;
    TriangleElement *roots[MAXIMUM_ROOTS];
    int numberOfRoots;
    java::ArrayList<Vector2Dd> outline;
    double size; // Largest distance between two vertices
    int sourceLevel; // 0: not a source
    bool directlyLit; // Scratch of the level computation
    int sourcePolygonIndex; // -1: not a source
    DiscontinuityTable discontinuities;
    LocalMesh *localMesh; // Owned; null without a local pass
    ClusterNode *clusterNode; // Borrowed from the solver's hierarchy

    // Not copyable: declared, not defined
    PatchMesh(const PatchMesh &);
    PatchMesh &operator=(const PatchMesh &);

  public:
    /**
    @param inPatch the patch
    @param inIndex position of the patch in the method's patch table
    @param nextElementId id of the next element; advanced by the roots created
    */
    PatchMesh(Patch *inPatch, int inIndex, int *nextElementId);
    ~PatchMesh();

    Patch *getPatch() const;
    int getIndex() const;
    const PatchFrame &getFrame() const;
    const ColorRgb &getReflectance() const;
    const ColorRgb &getSelfEmittedRadiance() const;
    int getNumberOfRoots() const;
    TriangleElement *getRoot(int i) const;
    const java::ArrayList<Vector2Dd> &getOutline() const;
    double getSize() const;

    int getSourceLevel() const;
    void setSourceLevel(int level);
    bool isDirectlyLit() const;
    void setDirectlyLit(bool value);
    int getSourcePolygonIndex() const;
    void setSourcePolygonIndex(int index);

    const DiscontinuityTable &getDiscontinuities() const;
    DiscontinuityTable *getDiscontinuitiesForUpdate();

    /** Length tolerance in the frame of the patch, relative to its size */
    double getLengthTolerance() const;

    /** The local pass of the last iteration, or null */
    const LocalMesh *getLocalMesh() const;
    LocalMesh *getLocalMeshForUpdate();
    ClusterNode *getClusterNode() const;
    void setClusterNode(ClusterNode *node);

    /** Replaces the local mesh (taking it) */
    void setLocalMesh(LocalMesh *value);

    /** Gives every root element the segments of the patch that cross it */
    void assignSegmentsToRoots();

    /** The leaf at the point of the frame, the nearest root's when the point is outside by rounding */
    const TriangleElement *leafAt(const Vector2Dd &point) const;
};

#endif
