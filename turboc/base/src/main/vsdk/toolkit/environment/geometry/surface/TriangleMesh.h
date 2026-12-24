#ifndef __TRIANGLE_MESH__
#define __TRIANGLE_MESH__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
class ArrayAllocator;
class SimpleMaterial;
class Image;
class Ray;
class RayHit;
class TriangleMeshGroup;
class InfinitePlane;

class TriangleMesh : public Surface {
private:
    String name;
    // Whether raster renderers must draw both windings of this surface. MIT
    // .ray scenes use two-sided triangle intersection, so their imported
    // meshes set this flag to keep the GPU result consistent with raytracing.
    BOOLEAN doubleSided;

    ArrayList<double> vertexPositions;
    ArrayList<double> vertexNormals;
    ArrayList<double> vertexBinormals;
    ArrayList<double> vertexTangents;
    ArrayList<double> vertexColors;
    ArrayList<BOOLEAN> vertexSelections;
    ArrayList<double> vertexUvs;

    ArrayList< ArrayList<int> > incidentTrianglesPerVertexArray;

    ArrayList<int> triangleIndexes;
    ArrayList<double> triangleNormals;

    ArrayList<SimpleMaterial*> materials;
    ArrayList<Image*> textures;

    ArrayList< ArrayList<int> > textureRanges;
    ArrayList< ArrayList<int> > materialRanges;

    BOOLEAN ownsMaterials;
    // Optional ray acceleration structure, see prepareAccelerationStructure
    TriangleAccelerationStructureSlot accelerationStructure;
    // Allocates the vertex and triangle arrays and, through the structures
    // built by prepareAccelerationStructure, their arrays (not owned)
    ArrayAllocator *arrayAllocator;

    void interpolateTriangleData(int triangleIndex, double u, double v, RayHit* outHit, const Vector3Dd& rayDirection) const;
    Vector3Dd faceNormal(int triangleIndex) const;
    BOOLEAN doIntersectionInternal(const Ray& inRay, RayHit* outHit, int* outTriangleIndex,
        RayQueryWorkspace* workspace) const;
    void fillTriangleHit(const Ray& inRay, int triangle, double t, double u, double v, RayHit* outHit) const;
    BOOLEAN getTrianglePoints(int index, Vector3Dd& p0, Vector3Dd& p1, Vector3Dd& p2) const;
    void fillTypedDetail(const Ray& ray, double t, int face, double u, double v,
        const Vector3Dd& p0, const Vector3Dd& p1, const Vector3Dd& p2,
        BOOLEAN normalReversed, RayHit* hit) const;

    double* calculateMinMaxPositions() const;

    void compactVertexArray(ArrayList<double>& values, int size, const ArrayList<BOOLEAN>& used, int n);
    static void moveRanges(ArrayList< ArrayList<int> >& ranges, const ArrayList<int>& triangleMap);
    void appendCutVertices(ArrayList<double>& values, int size, int n, const ArrayList<int>& cutEdges,
                           const ArrayList<double>& cutParameters);

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    TriangleMesh();
    TriangleMesh(const TriangleMesh& other);
    ~TriangleMesh();

    TriangleMesh* clone() const;
    // Mathematical copy; scene-owned materials and textures are not copied.
    virtual Geometry* copyGeometry() const;
    virtual RayFirstHitStatus::Value queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* hit, RayBoundary* boundary = NULL) const;
    virtual RayFirstHitStatus::Value querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
        RayHit* hit) const;
    virtual RayCrossingSupport::Value emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
        RayCrossingSink& sink) const;

    String getName() const;
    void setName(const String& name);
    BOOLEAN isDoubleSided() const;
    void setDoubleSided(BOOLEAN doubleSided);

    void getVertexAt(int i, Vertex& vertex) const;

    void initVertexPositionsArray(int n);
    void initVertexNormalsArray();
    void initVertexBinormalsArray();
    void initVertexTangentsArray();
    void initVertexColorsArray();
    void initVertexUvsArray();
    void initIncidentTrianglesPerVertexArray();

    void detachColors();
    void detachNormals();
    void detachUvs();

    void setVertexes(const ArrayList<Vertex>& vertexes, BOOLEAN withNormals, BOOLEAN withBinormals, BOOLEAN withTangents, BOOLEAN withUvs);

    void initTriangleArrays(int n);
    void setTriangles(const ArrayList<Triangle>& triangles);

    void setTextures(const ArrayList<Image*>& textures);
    void setMaterials(const ArrayList<SimpleMaterial*>& materials);
    void setOwnsMaterials(BOOLEAN owns);

    void setVertexAt(int i, const Vertex& vertex);
    void setTriangleAt(int i, const Triangle& triangle);

    int getNumVertices() const;
    int getNumTriangles() const;

    ArrayList<BOOLEAN>& getVertexSelections();

    ArrayList<double>& getVertexPositions();
    const ArrayList<double>& getVertexPositionsView() const { return vertexPositions; }
    ArrayList<double>& getVertexNormals();
    ArrayList<double>& getVertexBinormals();
    ArrayList<double>& getVertexTangents();
    ArrayList<double>& getVertexColors();
    ArrayList<double>& getVertexUvs();
    ArrayList<int>& getTriangleIndexes();
    ArrayList<double>& getTriangleNormals();
    const ArrayList<int>& getTriangleIndexesView() const { return triangleIndexes; }
    const ArrayList<double>& getTriangleNormalsView() const { return triangleNormals; }

    ArrayList<SimpleMaterial*>& getMaterials();
    ArrayList<Image*>& getTextures();
    Image* getTextureAt(int index) const;
    void setTextureAt(int index, Image* image);

    ArrayList< ArrayList<int> >& getTextureRanges();
    ArrayList<int> getTextureRangeAt(int spanRange) const;
    void setTextureRanges(const ArrayList< ArrayList<int> >& ranges);

    ArrayList< ArrayList<int> >& getMaterialRanges();
    ArrayList<int> getMaterialRangeAt(int spanRange) const;
    void setMaterialRanges(const ArrayList< ArrayList<int> >& ranges);

    /**
    @return the index in `getMaterials` of the material of a triangle, by the
    material ranges (0 for a triangle outside them), or -1 without materials
    */
    int getMaterialIndexOfTriangle(int triangleIndex) const;
    /** @return the texture of a triangle, by the texture ranges, or null */
    Image* getTextureOfTriangle(int triangleIndex) const;

    void calculateNormals();
    void reorientateNormals();

    /**
    Makes `doIntersectionFirstHit` use the given method: builds its
    acceleration structure (single threaded) unless one of the same method
    is already built for the current sizes; `BRUTE_FORCE` releases it. Also
    computes missing triangle normals. Call it before tracing from several
    threads: afterwards, calls with the same method only read. The result of
    the intersection does not depend on the method.

    The structure is a snapshot: the mutators of this class release it, but
    writes through the non const array getters (`getVertexPositions`,
    `getTriangleIndexes`) do not, so call `releaseAccelerationStructure` or
    this method again after them.
    */
    void prepareAccelerationStructure(TriangleMeshAccelerationMethod::Value method);
    void releaseAccelerationStructure();

    /**
    The allocator of the arrays of the mesh (not owned): the vertex and
    triangle arrays it holds move to arrays of the given allocator now (as
    `ZBuffer` and `HeightFieldSolid` do), and the ones it creates from now on
    (vertex and triangle arrays and the arrays of the acceleration structures
    it builds) use it too. An acceleration structure already built keeps its
    arrays: set the allocator before preparing the mesh. Vertex selections are
    not numeric arrays, and stay where they are.
    */
    void setArrayAllocator(ArrayAllocator *inArrayAllocator);
    /** @return the allocator of the mesh, `HeapArrayAllocator` by default */
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the mesh: its vertex and triangle arrays and its acceleration
    structure; materials, textures and ranges count as references only
    @return size in bytes
    */
    virtual int getSizeInBytes() const;
    /** True when the triangle normals are computed and the acceleration
    structure, if any, matches the current sizes: the queries then only
    read prepared data. An unprepared mesh still answers (brute force loop,
    normals evaluated per hit), and its queries never complete it. */
    BOOLEAN isPrepared() const;
    /** Current structure, null when the brute force loop is used */
    const TriangleAccelerationStructure* getAccelerationStructure() const;
    /** When a structure built for the current sizes exists: writes what
    `getMinMax` would return, without walking the vertices, and returns
    true */
    BOOLEAN getPreparedMinMax(double* outMinMax) const;

    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const;
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit,
        RayQueryWorkspace* workspace) const;
    BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit, int* outTriangleIndex,
        RayQueryWorkspace* workspace) const;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const;

    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);
    virtual void getBounds(GeometryBounds& result) const;
    virtual double* getMinMax() const;

    TriangleMeshGroup* exportToTriangleMeshGroup();

    void compact();
    String toString() const;

    void removeSelectedVertices();
    void slice(InfinitePlane& p);
};

#endif
