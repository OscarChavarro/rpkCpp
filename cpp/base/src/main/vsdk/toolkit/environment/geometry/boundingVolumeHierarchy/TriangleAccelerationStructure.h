#ifndef __TRIANGLE_ACCELERATION_STRUCTURE__
#define __TRIANGLE_ACCELERATION_STRUCTURE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"

class RayQueryWorkspace;

/**
Ray acceleration structure over the triangles of an indexed triangle mesh
(`TriangleMesh` arrays: three coordinates per vertex, three vertex indexes
per triangle). Every implementation answers exactly what the brute force
loop answers (`firstHitBruteForce`): the closest hit of
`Triangle::intersectRay`, ties resolved by the lowest triangle index, with
the same `t`, `u`, `v` values.

Built once, single threaded, before tracing; queries are read only and safe
from several threads. The structure is a snapshot of the mesh: it must be
rebuilt when the vertices or triangles change (`TriangleMesh` releases it
from its own mutators and checks the counts before using it).
*/
class ArrayAllocator;
class TriangleAccelerationStructure {
  protected:
    int builtVertexCount;
    int builtTriangleCount;
    double vertexBounds[6];
    // Allocates the arrays of `build` (those of the mesh, given by it; not owned)
    ArrayAllocator *arrayAllocator;

    /** Stores the sizes and the vertex bounds; every `build` calls it */
    void recordBuiltMesh(const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes);

  public:
    TriangleAccelerationStructure();
    virtual ~TriangleAccelerationStructure();

    /** The allocator of the arrays of the next `build` (not owned) */
    void setArrayAllocator(ArrayAllocator *inArrayAllocator);
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the structure, for the memory accounting of the mesh
    (`Entity::getSizeInBytes`): its fixed fields; the subclasses add their
    arrays
    @return size in bytes
    */
    virtual int getSizeInBytes() const;

    virtual TriangleMeshAccelerationMethod getMethod() const = 0;

    virtual void build(const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes) = 0;

    /**
    Closest hit of the ray against the triangles given to `build` (the same
    arrays must be passed). Returns false on a miss. Uses temporary scratch:
    for cold callers.
    */
    bool firstHit(const Ray &ray,
        const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle) const;

    /**
    `firstHit` with the scratch of the calling thread; the structure is only
    read, so threads with their own workspaces query it concurrently.
    @param workspace scratch of the calling thread, or nullptr for a
    temporary one
    */
    virtual bool firstHit(const Ray &ray,
        const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle,
        RayQueryWorkspace *workspace) const = 0;

    /** Caller owns the returned copy */
    virtual TriangleAccelerationStructure *copy() const = 0;

    /** Number of nodes, for reports */
    virtual long int getNodeCount() const = 0;

    /** Depth of the hierarchy (a single leaf has depth 1), for reports */
    virtual int getDepth() const = 0;

    /** True when built for meshes of these sizes */
    bool matches(int vertexCount, int triangleCount) const;

    /**
    Minimum and maximum vertex coordinates when built (x, y, z, X, Y, Z),
    computed exactly as `TriangleMesh::getMinMax`, which walks every vertex
    on each call: callers testing a ray against the mesh bounds use this
    copy instead.
    */
    void getVertexBounds(double *outMinMax) const;

    /** Enlarges `[lo, hi]` a little, so that rounding never hides a hit of
    `Triangle::intersectRay` inside it */
    static void padBox(double *lo, double *hi);

    /** Box of one triangle, padded with `padBox` */
    static void triangleBox(const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes, int triangle,
        double *lo, double *hi);

    /** `Triangle::intersectRay` over one triangle of the arrays */
    static bool testTriangle(const Ray &ray,
        const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes, int triangle,
        double &t, double &u, double &v);

    /** The reference result: every triangle is tested */
    static bool firstHitBruteForce(const Ray &ray,
        const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle);

    /** `firstHitBruteForce` counting into the statistics of the calling
    thread (`RaytraceStatistics` when the workspace is null) */
    static bool firstHitBruteForce(const Ray &ray,
        const java::ArrayList<double> &positions,
        const java::ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle,
        RayQueryWorkspace *workspace);

    /** New, unbuilt structure for the method; null for `BRUTE_FORCE` */
    static TriangleAccelerationStructure *create(TriangleMeshAccelerationMethod method);
};

/**
Owning slot for an optional `TriangleAccelerationStructure`, copied deeply,
so a class holding one keeps its implicit copy and assignment.
*/
class TriangleAccelerationStructureSlot {
  private:
    TriangleAccelerationStructure *structure;

  public:
    TriangleAccelerationStructureSlot();
    TriangleAccelerationStructureSlot(const TriangleAccelerationStructureSlot &other);
    TriangleAccelerationStructureSlot &operator=(const TriangleAccelerationStructureSlot &other);
    ~TriangleAccelerationStructureSlot();

    const TriangleAccelerationStructure *get() const;
    /** Takes ownership of `newStructure` (may be null) */
    void reset(TriangleAccelerationStructure *newStructure);
};

inline const TriangleAccelerationStructure *
TriangleAccelerationStructureSlot::get() const
{
    return structure;
}

#endif
