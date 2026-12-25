#ifndef __LOCAL_MESH__
#define __LOCAL_MESH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/QuadraticTriangle.h"

/**
The local pass of one patch ([LISC1993] section 6; doc/discontinuityMeshing.md,
"Local pass"): the patch polygon triangulated in its frame with the
discontinuity segments as constraint segments and the corners of the leaf
elements as constraint points, and a quadratic radiance on every triangle.
The node values (LinkShader) are shared by the neighbor triangles, except
across a contact (D0) segment, where each side takes the values of its own
leaves. A uniform grid over the triangles finds the one of a point.

It is built in three steps, so that the solver can spread the costly node
values of all the patches over its workers: the constructor triangulates and
places the nodes; shadeNodes computes the values of a range of nodes (ranges
that do not overlap can be shaded at the same time); finish builds the
triangles and the grid. Immutable once finished.
*/
class LocalMesh {
  private:
    // A node off a D0 edge is looked up this fraction of the way to the centroid of its triangle
    static const double SIDE_OFFSET;

    /// BORROW: patch mesh that owns this local mesh; outlives it.
    const PatchMesh *meshRef;
    /// OWN: elements deleted in `LocalMesh::~LocalMesh`.
    ArrayList<QuadraticTriangle *> triangles; // Owned
    double minimumX;
    double minimumY;
    double cellWidth;
    double cellHeight;
    int columns;
    int rows;
    ArrayList<int> cellStart; // rows * columns + 1 offsets into cellTriangles
    ArrayList<int> cellTriangles;

    // Between the constructor and finish
    ArrayList<Vector2Dd> nodePoint;
    /// ARENA: leaves of the element trees of the patch mesh; deleted with it.
    ArrayList<const TriangleElement *> nodeLeaf;
    ArrayList<BOOLEAN> nodeShared;
    ArrayList<ColorRgb> nodeValue;
    ArrayList<int> triangleNodes; // 6 per triangle
    ArrayList<Vector2Dd> triangleCorners; // 3 per triangle

    // Not copyable: declared, not defined
    LocalMesh(const LocalMesh &);
    LocalMesh &operator=(const LocalMesh &);

    /// BORROW: `elementRef`, `cornersRef`: valid during the call; never deleted here.
    static void collectCorners(const TriangleElement *elementRef, ArrayList<Vector2Dd> *cornersRef);
    void buildGrid();
    /// BORROW: `c0Ref`, `c1Ref`, `r0Ref`, `r1Ref`: valid during the call; never deleted here.
    void cellRange(double x0, double x1, double y0, double y1, int *c0Ref, int *c1Ref, int *r0Ref, int *r1Ref) const;

  public:
    /** Triangulates the patch and places the nodes, without values yet */
    /// BORROW: `inMeshRef`: kept in attribute `meshRef` (see its owner); never deleted here.
    LocalMesh(const PatchMesh *inMeshRef, const PolygonTriangulator &triangulator);
    ~LocalMesh();

    int getNumberOfNodes() const;

    /**
    Computes the values of the nodes first to last - 1
    @param recomputeVisibility for shading method D, see LinkShader
    */
    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call; never deleted here.
    void shadeNodes(
        int first,
        int last,
        LinkShader::Method method,
        BOOLEAN recomputeVisibility,
        const GalerkinVisibilityQuery *visibilityQueryRef,
        WorkerScratch *scratchRef,
        double epsilon);

    /** Builds the quadratic triangles from the node values and the grid; releases the nodes */
    void finish();

    int getNumberOfTriangles() const;

    /** The interpolated radiance at a point of the patch, in its frame */
    ColorRgb radianceAt(const Vector2Dd &point) const;
};

#endif
