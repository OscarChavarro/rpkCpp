#ifndef __MGF_VERTEX_FACE_ENTITY_SUPPORT__
#define __MGF_VERTEX_FACE_ENTITY_SUPPORT__

#include "vsdk/toolkit/common/linealAlgebra/CoordinateAxis.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexContext.h"

class _MgfVertexFaceEntitySupport {
  private:
    static constexpr int MAXIMUM_FACE_VERTICES = 100;
    static long transformXid(const _MgfTransformContext *xf);
    static int doDiscreteConic(const java::ArrayList<java::String> &argv, _MgfReaderState *state);
    static int getVertex(const java::String &name, _MgfReaderState *state, Vector3Dd *point, double epsilon);
    static void addFace(int vertex0, int vertex1, int vertex2, int vertex3, bool twoSided, const _MgfReaderState *state);
    static Vector3Dd *faceNormal(int numberOfVertices, const Vector3Dd *points, Vector3Dd *normal, double epsilon);
    static void vectorProject(Vector2Dd &r, const Vector3Dd &p, CoordinateAxis i);
    static bool faceIsConvex(int numberOfVertices, const Vector3Dd *points, const Vector3Dd *normal);
    static bool pointInsideTriangle2D(const Vector2Dd *p, const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, double epsilon);
    static bool segmentsIntersect2D(const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, const Vector2Dd *p4, double epsilon);
    static void doComplexFace(int n, const int *v, const Vector3Dd *points, Vector3Dd *normal, bool twoSided, _MgfReaderState *state, double epsilon);

  public:
    static int handleVertexEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state);
    static int handleFaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *state);
    static int handleSurfaceEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *state);
    static void initGeometryContextTables(_MgfReaderState *state);
    static _MgfVertexContext *getNamedVertex(const java::String &name, _MgfReaderState *state);
};

#endif
