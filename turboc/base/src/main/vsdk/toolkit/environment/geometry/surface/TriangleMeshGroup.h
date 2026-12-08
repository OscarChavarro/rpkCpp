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
    ArrayList<SimpleMaterial*> ownedMaterials;
    ArrayList<Image*> ownedTextures;

    // Top level ray acceleration over the meshes (the TLAS role of the
    // Vulkan raytracer), see prepareAccelerationStructures. Valid while
    // preparedMeshCount == meshes.size(); -1 when there is none.
    BinnedSahHierarchy meshHierarchy;
    // Allocates the arrays of the mesh hierarchy (not owned)
    ArrayAllocator *arrayAllocator;
    long int preparedMeshCount;
    double preparedBounds[6];

    double* computeMinMaxPositions() const;
    void buildMeshHierarchy();

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    TriangleMeshGroup();
    TriangleMeshGroup(const ArrayList<TriangleMesh>& meshes);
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

    virtual double* getMinMax() const;
    void calculateMinMaxPositions() const;

    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const;
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHit,
        RayQueryWorkspace* workspace) const;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const;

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
    void setArrayAllocator(ArrayAllocator *inArrayAllocator);
    /** @return the allocator of the group, `HeapArrayAllocator` by default */
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the group: its meshes, the hierarchy over them and its fixed
    fields
    @return size in bytes
    */
    virtual int getSizeInBytes() const;

    void prepareAccelerationStructures(TriangleMeshAccelerationMethod::Value method);
    /** `getMinMax` from the prepared structures, when every mesh has one */
    BOOLEAN getPreparedMinMax(double* outMinMax) const;
    /** Top level hierarchy over the meshes, or null when not prepared */
    const BinnedSahHierarchy* getMeshHierarchy() const;

    virtual int doContainmentTest(const Vector3Dd& p, double distanceTolerance);

    String toString() const;

    TriangleMeshGroup* exportToTriangleMeshGroup();
};

#endif
