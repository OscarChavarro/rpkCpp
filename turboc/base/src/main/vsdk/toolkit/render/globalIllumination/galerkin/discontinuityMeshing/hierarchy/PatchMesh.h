#ifndef __PATCH_MESH__
#define __PATCH_MESH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/PatchFrame.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleElement.h"

/**
The element trees of one patch (a face of the GalerkinFaceTable of the
solve, here called a patch): its face, the index of its twin face, the
identifier of its material (two patches share a material when their
identifiers are equal), its frame, its outline in the frame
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
    static const int MAXIMUM_ROOTS = 2;
    static const double RELATIVE_TOLERANCE;

    PlanarFace face;
    int faceIndex;
    int twinFaceIndex; // -1: no twin
    int materialId; // -1: no material
    int index;
    PatchFrame frame;
    ColorRgb reflectance;
    ColorRgb selfEmittedRadiance;
    TriangleElement *roots[MAXIMUM_ROOTS];
    int numberOfRoots;
    ArrayList<Vector2Dd> outline;
    double size; // Largest distance between two vertices
    int sourceLevel; // 0: not a source
    BOOLEAN directlyLit; // Scratch of the level computation
    int sourcePolygonIndex; // -1: not a source
    DiscontinuityTable discontinuities;
    LocalMesh *localMesh; // Owned; null without a local pass
    ClusterNode *clusterNode; // Borrowed from the solver's hierarchy

    // Not copyable: declared, not defined
    PatchMesh(const PatchMesh &);
    PatchMesh &operator=(const PatchMesh &);

  public:
    /**
    @param faces the face table of the solve
    @param inFaceIndex the face of the patch in the table
    @param inMaterialId identifier of the material of the patch, -1 for none
    @param inIndex position of the patch in the method's patch table
    @param nextElementId id of the next element; advanced by the roots created
    */
    PatchMesh(const GalerkinFaceTable &faces, int inFaceIndex, int inMaterialId, int inIndex, int *nextElementId);
    ~PatchMesh();

    const PlanarFace &getFace() const;
    int getFaceIndex() const;
    /** The face index of the twin of the patch, -1 when it has none */
    int getTwinFaceIndex() const;
    int getMaterialId() const;
    int getIndex() const;
    const PatchFrame &getFrame() const;
    const ColorRgb &getReflectance() const;
    const ColorRgb &getSelfEmittedRadiance() const;
    int getNumberOfRoots() const;
    TriangleElement *getRoot(int i) const;
    const ArrayList<Vector2Dd> &getOutline() const;
    double getSize() const;

    int getSourceLevel() const;
    void setSourceLevel(int level);
    BOOLEAN isDirectlyLit() const;
    void setDirectlyLit(BOOLEAN value);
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
