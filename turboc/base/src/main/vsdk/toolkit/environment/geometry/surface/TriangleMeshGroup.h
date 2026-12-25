#ifndef __TRIANGLE_MESH_GROUP__
#define __TRIANGLE_MESH_GROUP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
class ArrayAllocator;
class Image;
class Ray;
class RayHit;

class TriangleMeshGroup : public Surface {
private:
    ArrayList<TriangleMesh> meshes;
    /// Materials and textures of the meshes deleted with this group (see
    /// `takeOwnershipOfMeshResources`); a copy of the group does not own them
    /// OWN: elements deleted in `TriangleMeshGroup::~TriangleMeshGroup`.
    ArrayList<SimpleMaterial*> ownedMaterials;
    /// OWN: elements deleted in `TriangleMeshGroup::~TriangleMeshGroup`.
    ArrayList<Image*> ownedTextures;

    // Top level ray acceleration over the meshes (the TLAS role of the
    // Vulkan raytracer), see prepareAccelerationStructures. Valid while
    // preparedMeshCount == meshes.size(); -1 when there is none.
    BinnedSahHierarchy meshHierarchy;
    // Allocates the arrays of the mesh hierarchy (not owned)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object; never deleted here.
    ArrayAllocator *arrayAllocatorRef;
    long int preparedMeshCount;
    double preparedBounds[6];

    /// OWN (return): new object; the caller deletes it.
    double* computeMinMaxPositions() const;
    void buildMeshHierarchy();

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    TriangleMeshGroup();
    TriangleMeshGroup(const ArrayList<TriangleMesh>& meshes);
    /** The copy borrows the materials and textures of the meshes */
    TriangleMeshGroup(const TriangleMeshGroup& group);
    virtual ~TriangleMeshGroup();

    /**
    Makes this group delete, with itself, the materials and textures its
    meshes reference now (each one once, also when several meshes share
    it). Meant for readers that build the meshes of a group: a mesh kept by
    value in the group does not own its materials, as copies of it are made
    when the group grows.
    */
    void takeOwnershipOfMeshResources();

    ArrayList<TriangleMesh>& getMeshes();
    void setMeshes(const ArrayList<TriangleMesh>& meshes);
    void addMesh(const TriangleMesh& mesh);
    TriangleMesh& getMeshAt(int index);

    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;
    void calculateMinMaxPositions() const;

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;

    /**
    `TriangleMesh::prepareAccelerationStructure` on every mesh and, unless
    the method is `BRUTE_FORCE`, a `BinnedSahHierarchy` ([WALD2007]) over the
    mesh boxes, so a ray visits the meshes nearest first instead of all of
    them. Single threaded and idempotent: a second call with the same method
    and unchanged meshes only reads. The hit does not depend on the method.
    `setMeshes` / `addMesh` drop the top level; changes made to the meshes
    through `getMeshes` / `getMeshAt` require calling this method again.
    */
    /** The allocator of the arrays of the mesh hierarchy built from now on
    (each mesh has its own, `TriangleMesh::setArrayAllocator`; not owned) */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner); never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /** @return the allocator of the group, `HeapArrayAllocator` by default */
    /// BORROW (return): attribute `arrayAllocatorRef`; never deleted by the caller.
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the group: its meshes, the hierarchy over them and its fixed
    fields
    @return size in bytes
    */
    virtual int getSizeInBytes() const;

    void prepareAccelerationStructures(TriangleMeshAccelerationMethod::Value method);
    /** `getMinMax` from the prepared structures, when every mesh has one */
    /// BORROW: `outMinMaxRef`: valid during the call; never deleted here.
    BOOLEAN getPreparedMinMax(double* outMinMaxRef) const;
    /** Top level hierarchy over the meshes, or null when not prepared */
    /// BORROW (return): address of `meshHierarchy`; never deleted by the caller.
    const BinnedSahHierarchy* getMeshHierarchy() const;

    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);

    String toString() const;

    /** A copy of this group, which must outlive it (see the copy constructor) */
    /// OWN (return): new object, as in the other surfaces; the caller deletes it.
    TriangleMeshGroup* exportToTriangleMeshGroup();
private:
    // Not copyable by assignment: declared and not defined
    TriangleMeshGroup& operator=(const TriangleMeshGroup&);
};

#endif
