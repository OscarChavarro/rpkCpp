//= References:                                                             =
//= [WALD2007] Wald, Ingo. "On fast Construction of SAH-based Bounding      =
//=     Volume Hierarchies". Proceedings of the 2007 IEEE Symposium on      =
//=     Interactive Ray Tracing, 2007, pp. 33-40.                           =

#ifndef __BINNED_SAH_HIERARCHY__
#define __BINNED_SAH_HIERARCHY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

class ArrayAllocator;
class BinnedSahTraversalWorkspace;

/**
Leaf test of `BinnedSahHierarchy::traverseClosest`: tests one primitive and
lowers `inOutBestT` when it finds a closer hit (or applies its own tie
rule). The traversal only skips nodes whose entry is beyond `inOutBestT`.
*/
class BinnedSahLeafVisitor {
  public:
    virtual ~BinnedSahLeafVisitor();
    virtual void visit(int primitive, double &inOutBestT) = 0;
};

/**
Leaf test of `BinnedSahHierarchy::traverse`: as `BinnedSahLeafVisitor`, and
it may end the traversal by returning true (any-hit queries).
*/
class BinnedSahStoppingLeafVisitor {
  public:
    virtual ~BinnedSahStoppingLeafVisitor();
    virtual BOOLEAN visit(int primitive, double &inOutBestT) = 0;
};

/**
Binary bounding volume hierarchy over axis aligned primitive boxes, built
top-down with the binned surface area heuristic of [WALD2007].3. It is the
single builder of vitral for binary hierarchies: it serves the triangles of
a mesh (`BinnedSahTriangleHierarchy`, bottom level), the meshes of a
`TriangleMeshGroup` and the transformed instances of a
`BinnedSahInstanceHierarchy` (top level), and the Vulkan 1.4 raytracer
uploads its result to the GPU for the compute path without
`VK_KHR_acceleration_structure`. The output follows the flat binary tree
contract of `doc/flatBinaryTreeContract.md`, and is stored in its flat
form: primitive arrays of node bounds, node links and primitive ids. Its traversal is the one of
`casTraverseBlas` in `computeAccelerationStructure.glsl`: a stack, nearest
child first, nodes farther than the closest hit skipped.

Build, following [WALD2007].3: primitives are binned by the centroid of
their box into `BIN_COUNT` bins that uniformly subdivide the centroid bounds
([WALD2007].3.1, .3.3); each bin keeps its count and the full 3D box of its
members, grown from a negative box ([WALD2007].3.4); the cost
`A_L N_L + A_R N_R` of the `BIN_COUNT - 1` partitions is evaluated with one
sweep from each side ([WALD2007].3.1, .3.5); the build rearranges one
primitive id array, with a temporary array ([WALD2007].3.6).

Deviations from [WALD2007]:
- the three axes are binned, not only the widest one (the alternative
  mentioned in [WALD2007].3.1);
- 12 bins (16 recommended, 4 already reasonable, [WALD2007].3.7);
- bin index clamped to `[0, BIN_COUNT - 1]` instead of the `K(1 - epsilon)`
  factor of [WALD2007].3.3;
- termination ([WALD2007].3.8): a node with all its centroids at one point
  is split in halves instead of becoming a leaf, a split more expensive
  than the leaf is still taken while the node holds more than twice
  `maximumLeafSize` primitives, and the depth is capped by
  `MAXIMUM_DEPTH` (bounded traversal stack);
- single threaded and deterministic: the parallel build of [WALD2007].4 is
  not used, so it runs on every vitral platform.
*/
class BinnedSahHierarchy {
  public:
    enum {
        BIN_COUNT = 12,
        MAXIMUM_DEPTH = 30,
        /** Leaf size of `build` when none is given (bottom level) */
        DEFAULT_MAXIMUM_LEAF_SIZE = 4,
        /** Traversal stack; it never holds more than `MAXIMUM_DEPTH + 1`
        entries */
        STACK_SIZE = 64
    };

  private:
    // The flat binary tree of doc/flatBinaryTreeContract.md, as primitive
    // arrays: six bounds per node (lo x, y, z, hi x, y, z), two links per node
    // (leftOrFirst, count) and the primitive ids in leaf order.
    ArrayList<double> nodeBounds;
    ArrayList<int> nodeLinks;
    ArrayList<int> primitiveOrder;
    // Allocates the arrays above (not owned)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object; never deleted here.
    ArrayAllocator *arrayAllocatorRef;

  public:
    BinnedSahHierarchy();

    /** The allocator of the arrays of the next `build` (not owned) */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner); never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /// BORROW (return): attribute `arrayAllocatorRef`; never deleted by the caller.
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the hierarchy, for memory accounting (`Entity::getSizeInBytes`):
    its node and primitive arrays and its fixed fields
    @return size in bytes
    */
    int getSizeInBytes() const;

    /**
    @param boxes six values per primitive: lo x, y, z, hi x, y, z. Callers
    pad the boxes so rounding never hides a hit. An empty box (lo > hi)
    is allowed: its primitive is never reached.
    @param maximumLeafSize leaves are split while they hold more primitives
    than this and a split is cheaper (SAH), or while they hold more than
    twice this; values below 1 count as 1. Top levels over instances use 1,
    as a hardware TLAS.
    */
    void build(const ArrayList<double> &boxes,
        int maximumLeafSize = DEFAULT_MAXIMUM_LEAF_SIZE);

    /**
    Names the entries of the last `build` by the caller's ids: the entry `e` of
    the primitive order becomes `primitiveIds[e]`. For a caller that builds with
    the boxes of only some of its primitives.
    @param primitiveIds an id for each box given to `build`
    */
    void renumberPrimitives(const ArrayList<int> &primitiveIds);

    /**
    Closest hit traversal: calls the visitor for the primitives of every
    leaf the ray reaches before `inOutBestT`, nearest nodes first. A node
    whose entry equals `inOutBestT` is still visited, so a visitor
    resolving ties by primitive index gets the same answer as a linear
    loop. Returns false when the stack would overflow (not reachable with
    `MAXIMUM_DEPTH < STACK_SIZE`); the caller then uses its linear loop.
    Node visits and leaf entries are reported to `RaytraceStatistics` as
    instance level work (`recordInstanceLevelTraversal`).
    */
    BOOLEAN traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
        double &inOutBestT) const;

    /**
    `traverseClosest` with the stacks of one level of a caller-owned
    workspace (a temporary one when it is NULL).
    @param workspaceRef scratch of the calling thread, or NULL
    @param level nesting level of the traversal in the query
    (`BinnedSahTraversalWorkspace::INSTANCE_LEVEL`, `MESH_LEVEL`...)
    */
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    BOOLEAN traverseClosest(const Ray &ray, BinnedSahLeafVisitor &visitor,
        double &inOutBestT, BinnedSahTraversalWorkspace *workspaceRef,
        int level) const;

    /**
    The traversal of `traverseClosest` for callers that keep their own
    statistics and may stop early: the visitor ends the traversal by
    returning true, and node visits and leaf entries are added to the given
    counters instead of being reported to `RaytraceStatistics` (nothing
    static is written, so concurrent callers share the hierarchy freely).
    Node entry is clipped at parameter zero: a caller with a minimum
    parameter applies it in its visitor. Returns false when the stack would
    overflow, as `traverseClosest`.
    */
    BOOLEAN traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
        double &inOutBestT, long int &nodeVisits, long int &entryTests) const;

    /**
    `traverse` with the stacks of one level of a caller-owned workspace (a
    temporary one when it is NULL).
    @param workspaceRef scratch of the calling thread, or NULL
    @param level nesting level of the traversal in the query
    */
    /// BORROW: `workspaceRef`: valid during the call; never deleted here.
    BOOLEAN traverse(const Ray &ray, BinnedSahStoppingLeafVisitor &visitor,
        double &inOutBestT, long int &nodeVisits, long int &entryTests,
        BinnedSahTraversalWorkspace *workspaceRef, int level) const;
    /** Node boxes, six values per node: lo x, y, z, hi x, y, z */
    const ArrayList<double> &getNodeBounds() const;
    /** Node links, two values per node: leftOrFirst, count */
    const ArrayList<int> &getNodeLinks() const;
    /** Primitive ids in leaf order */
    const ArrayList<int> &getPrimitiveOrder() const;
    /** First child (inner node) or first position in the primitive order
    (leaf) of a node */
    int getLeftOrFirst(int node) const;
    /** Number of primitives of a leaf, 0 for an inner node */
    int getCount(int node) const;
    long int getNodeCount() const;
    /** Depth of the hierarchy (a single leaf has depth 1) */
    int getDepth() const;

    /** Slab entry parameters of a ray, shared by the traversals */
    class RaySlab {
      private:
        double origin[3];
        double inverse[3];
        BOOLEAN parallel[3];

      public:
        explicit RaySlab(const Ray &ray);
        /** Entry parameter of the ray in the box of a node clipped to
        [0, tMax], or -1 on a miss or an empty box (`casSlab`)
        @param boundsRef node boxes, six values per node (`getNodeBounds`)
        @param node index of the node */
        /// BORROW: `boundsRef`: valid during the call; never deleted here.
        double entry(const double *boundsRef, int node, double tMax) const;

        /// BORROW (return): array `origin`; never deleted by the caller.
        const double *getOrigin() const { return origin; }
        /// BORROW (return): array `inverse`; never deleted by the caller.
        const double *getInverse() const { return inverse; }
        /// BORROW (return): array `parallel`; never deleted by the caller.
        const BOOLEAN *getParallel() const { return parallel; }
    };
};

inline double
BinnedSahHierarchy::RaySlab::entry(const double *boundsRef, int node, double tMax) const
{
    double tNear = 0.0;
    double tFar = tMax;
    const long int base = 6L * node;
    for (int a = 0; a < 3; a++) {
        const double minimum = boundsRef[base + a];
        const double maximum = boundsRef[base + 3 + a];
        // Empty box (the negative box of an empty instance or mesh): the
        // swap below would otherwise turn it into a box that is entered.
        if (minimum > maximum) {
            return -1.0;
        }
        if (parallel[a]) {
            if (origin[a] < minimum || origin[a] > maximum) {
                return -1.0;
            }
            continue;
        }
        double t0 = (minimum - origin[a]) * inverse[a];
        double t1 = (maximum - origin[a]) * inverse[a];
        if (t0 > t1) {
            const double swap = t0;
            t0 = t1;
            t1 = swap;
        }
        tNear = t0 > tNear ? t0 : tNear;
        tFar = t1 < tFar ? t1 : tFar;
        if (tNear > tFar) {
            return -1.0;
        }
    }
    return tNear;
}

#endif
