#ifndef __TRNGL_ACCLRTN_STRCTR__
#define __TRNGL_ACCLRTN_STRCTR__

#include "vsdk/toolkit/common/VSDK.h"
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
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object; never deleted here.
    ArrayAllocator *arrayAllocatorRef;

    /** Stores the sizes and the vertex bounds; every `build` calls it */
    void recordBuiltMesh(const ArrayList<double> &positions,
        const ArrayList<int> &indexes);

  public:
    TriangleAccelerationStructure();
    virtual ~TriangleAccelerationStructure();

    /** The allocator of the arrays of the next `build` (not owned) */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner); never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /// BORROW (return): attribute `arrayAllocatorRef`; never deleted by the caller.
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the structure, for the memory accounting of the mesh
    (`Entity::getSizeInBytes`): its fixed fields; the subclasses add their
    arrays
    @return size in bytes
    */
    virtual int getSizeInBytes() const;

    virtual TriangleMeshAccelerationMethod::Value getMethod() const = 0;

    virtual void build(const ArrayList<double> &positions,
        const ArrayList<int> &indexes) = 0;

    /**
    Closest hit of the ray against the triangles given to `build` (the same
    arrays must be passed). Returns false on a miss. Uses temporary scratch:
    for cold callers.
    */
    BOOLEAN firstHit(const Ray &ray,
        const ArrayList<double> &positions,
        const ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle) const;

    /**
    `firstHit` with the scratch of the calling thread; the structure is only
    read, so threads with their own workspaces query it concurrently.
    @param workspaceRef scratch of the calling thread, or NULL for a temporary
    one
    */
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    virtual BOOLEAN firstHit(const Ray &ray,
        const ArrayList<double> &positions,
        const ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle,
        RayQueryWorkspace *workspaceRef) const = 0;

    /** Caller owns the returned copy */
    /// OWN (return): new object; the caller deletes it.
    virtual TriangleAccelerationStructure *copy() const = 0;

    /** Number of nodes, for reports */
    virtual long int getNodeCount() const = 0;

    /** Depth of the hierarchy (a single leaf has depth 1), for reports */
    virtual int getDepth() const = 0;

    /** True when built for meshes of these sizes */
    BOOLEAN matches(int vertexCount, int triangleCount) const;

    /**
    Minimum and maximum vertex coordinates when built (x, y, z, X, Y, Z),
    computed exactly as `TriangleMesh::getMinMax`, which walks every vertex
    on each call: callers testing a ray against the mesh bounds use this
    copy instead.
    */
    /// BORROW: `outMinMaxRef`: valid during the call; never deleted here.
    void getVertexBounds(double *outMinMaxRef) const;

    /** Enlarges `[lo, hi]` a little, so that rounding never hides a hit of
    `Triangle::intersectRay` inside it */
    /// BORROW: `loRef`, `hiRef`: valid during the call; never deleted here.
    static void padBox(double *loRef, double *hiRef);

    /** Box of one triangle, padded with `padBox` */
    /// BORROW: `loRef`, `hiRef`: valid during the call; never deleted here.
    static void triangleBox(const ArrayList<double> &positions,
        const ArrayList<int> &indexes, int triangle,
        double *loRef, double *hiRef);

    /** `Triangle::intersectRay` over one triangle of the arrays */
    static BOOLEAN testTriangle(const Ray &ray,
        const ArrayList<double> &positions,
        const ArrayList<int> &indexes, int triangle,
        double &t, double &u, double &v);

    /** The reference result: every triangle is tested */
    static BOOLEAN firstHitBruteForce(const Ray &ray,
        const ArrayList<double> &positions,
        const ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle);

    /** `firstHitBruteForce` counting into the statistics of the calling
    thread (`RaytraceStatistics` when the workspace is null) */
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    static BOOLEAN firstHitBruteForce(const Ray &ray,
        const ArrayList<double> &positions,
        const ArrayList<int> &indexes,
        double &outT, double &outU, double &outV, int &outTriangle,
        RayQueryWorkspace *workspaceRef);

    /** New, unbuilt structure for the method; null for `BRUTE_FORCE` */
    /// OWN (return): new object; the caller deletes it.
    static TriangleAccelerationStructure *create(TriangleMeshAccelerationMethod::Value method);
};

/**
Owning slot for an optional `TriangleAccelerationStructure`, copied deeply,
so a class holding one keeps its implicit copy and assignment.
*/
class TriangleAccelerationStructureSlot {
  private:
    /// OWN: deleted in `TriangleAccelerationStructureSlot::reset`,
    /// `TriangleAccelerationStructureSlot::~TriangleAccelerationStructureSlot`.
    TriangleAccelerationStructure *structure;

  public:
    TriangleAccelerationStructureSlot();
    TriangleAccelerationStructureSlot(const TriangleAccelerationStructureSlot &other);
    TriangleAccelerationStructureSlot &operator=(const TriangleAccelerationStructureSlot &other);
    ~TriangleAccelerationStructureSlot();

    /// BORROW (return): attribute `structure`; never deleted by the caller.
    const TriangleAccelerationStructure *get() const;
    /** Takes ownership of `newStructure` (may be null) */
    /// OWN: `newStructure`: ownership passes to this slot; deleted in the next `reset` or in the
    /// destructor.
    void reset(TriangleAccelerationStructure *newStructure);
};

inline const TriangleAccelerationStructure *
TriangleAccelerationStructureSlot::get() const
{
    return structure;
}

#endif
