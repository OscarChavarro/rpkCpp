#ifndef __MGF_VERTEX_FACE_ENTITY_SUPPORT__
#define __MGF_VERTEX_FACE_ENTITY_SUPPORT__

#include "vsdk/toolkit/common/linealAlgebra/CoordinateAxis.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/context/TransformStackContext.h"
#include "vsdk/toolkit/io/context/VertexContext.h"

class MgfVertexFaceEntitySupport {
  private:
    static constexpr int MAXIMUM_FACE_VERTICES = 100;
    static long transformXid(const TransformStackContext *xf);
    static int doDiscreteConic(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context);
    static int getVertex(const java::String &name, ParseRuntimeContext *context, Vector3Dd *point, double epsilon);
    static void addFace(int vertex0, int vertex1, int vertex2, int vertex3, bool twoSided, const ParseRuntimeContext *context);
    static Vector3Dd *faceNormal(int numberOfVertices, const Vector3Dd *points, Vector3Dd *normal, double epsilon);
    static void vectorProject(Vector2Dd &r, const Vector3Dd &p, CoordinateAxis i);
    static bool faceIsConvex(int numberOfVertices, const Vector3Dd *points, const Vector3Dd *normal);
    static bool pointInsideTriangle2D(const Vector2Dd *p, const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, double epsilon);
    static bool segmentsIntersect2D(const Vector2Dd *p1, const Vector2Dd *p2, const Vector2Dd *p3, const Vector2Dd *p4, double epsilon);
    static void doComplexFace(int n, const int *v, const Vector3Dd *points, Vector3Dd *normal, bool twoSided, ParseRuntimeContext *context, double epsilon);

  public:
    static int handleVertexEntity(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static int handleFaceEntity(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context);
    static int handleFaceWithHolesEntity(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context);
    static int handleSurfaceEntity(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context);
    static void initGeometryContextTables(ParseRuntimeContext *context);
    static VertexContext *getNamedVertex(const java::String &name, ParseRuntimeContext *context);
};

#endif
