#ifndef __LOCAL_MESH__
#define __LOCAL_MESH__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulator.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/reconstruction/QuadraticTriangle.h"

/**
The local pass of one patch ([LISC1993] section 6; doc/discontinuityMeshing.md,
"Local pass"): the patch polygon triangulated in its frame with the
discontinuity segments as constraint segments and the corners of the leaf
elements as constraint points, and a quadratic radiance on every triangle.
The node values (LinkShader) are shared by the neighbor triangles, except
across a contact (D0) segment, where each side takes the values of its own
leaves. A uniform grid over the triangles finds the one of a point.
Immutable once built.
*/
class LocalMesh {
  private:
    // A node off a D0 edge is looked up this fraction of the way to the centroid of its triangle
    static constexpr double SIDE_OFFSET = 1.0e-3;

    const PatchMesh *mesh;
    java::ArrayList<QuadraticTriangle *> triangles; // Owned
    double minimumX;
    double minimumY;
    double cellWidth;
    double cellHeight;
    int columns;
    int rows;
    java::ArrayList<int> cellStart; // rows * columns + 1 offsets into cellTriangles
    java::ArrayList<int> cellTriangles;

    // Not copyable: declared, not defined
    LocalMesh(const LocalMesh &);
    LocalMesh &operator=(const LocalMesh &);

    static void collectCorners(const TriangleElement *element, java::ArrayList<Vector2Dd> *corners);
    void buildGrid();
    void cellRange(double x0, double x1, double y0, double y1, int *c0, int *c1, int *r0, int *r1) const;

  public:
    /**
    @param recomputeVisibility for shading method D, see LinkShader
    */
    LocalMesh(
        const PatchMesh *inMesh,
        const PolygonTriangulator &triangulator,
        LinkShader::Method method,
        bool recomputeVisibility,
        const SceneQuery *sceneQuery,
        WorkerScratch *scratch,
        double epsilon);
    ~LocalMesh();

    int getNumberOfTriangles() const;

    /** The interpolated radiance at a point of the patch, in its frame */
    ColorRgb radianceAt(const Vector2Dd &point) const;
};

#endif
