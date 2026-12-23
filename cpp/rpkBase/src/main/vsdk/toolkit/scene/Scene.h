#ifndef __SCENE__
#define __SCENE__

#include "vsdk/toolkit/environment/geometry/patchHierarchy/Compound.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/PatchSet.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/MeshSurface.h"
#include "vsdk/toolkit/scene/RpkBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/scene/FaceBoundsTable.h"
#include "vsdk/toolkit/scene/DirectPotentialTable.h"
#include "vsdk/toolkit/scene/FaceVisibilityTable.h"
#include "vsdk/toolkit/environment/geometry/elements/FaceColorTable.h"
#include "vsdk/toolkit/scene/RadianceElementTable.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/scene/SceneRadiometry.h"

class Scene {
  private:
    void deleteRadianceElements();
    static const char *compoundType;
    static const char *meshSurfaceType;
    static const char *patchSetType;
    static const char *unknownType;

    static const char *printGeometryType(GeometryClassId id);
    static void printSurfaceMesh(const MeshSurface *mesh, int level);
    static void printCompound(const Compound *geometry);
    static void printPatchSet(const PatchSet *patchSet);
    void printGeometries() const;
    void printClusteredGeometries() const;
    void printPatches() const;
    void printSceneQuery() const;
    static void printClusterHierarchy(const RpkGeometry *node, int level, int *elementCount);

    // Face table: every patch of the scene, in depth-first order of
    // clusteredRootGeometry, indexed by Patch::getFaceIndex(). Owned array,
    // patches not owned. Each geometry and cluster covers a contiguous range.
    Patch **faceTable;
    int numberOfFaces;
    FaceBoundsTable *faceBounds; // Owned; bounds of the faceTable entries
    DirectPotentialTable *directPotentials; // Owned; direct potential of the faceTable entries
    FaceVisibilityTable *faceVisibility; // Owned; direct visibility of the faceTable entries
    FaceColorTable *faceColors; // Owned; display color of the faceTable entries
    RadianceElementTable *radianceElements; // Owned table; top-level radiance element of the faceTable entries
    SceneAccelerationMethod accelerationMethod; // Index of sceneQuery; WALD2007 unless an option says otherwise
    SceneQuery *sceneQuery; // Owned; built by buildSceneQuery
    SceneQueryWorkspace *sceneQueryWorkspace; // Owned; query scratch of the single-threaded callers
    SceneRadiometry radiometry; // Radiometric summary of patchList; set while the scene is being built
    long acceptedCameraVersion; // Camera modification version of the last acceptCameraChange; -1 before it
    static void collectFaces(RpkGeometry *geometry, Patch **table, int capacity, int *count, int *conflicts);

  public:
    RpkBackground *background;
    Camera *camera;
    java::ArrayList<RpkGeometry *> *geometryList;
    java::ArrayList<RpkGeometry *> *clusteredGeometryList;
    RpkGeometry *clusteredRootGeometry;

    // The list of all patches in the current scene
    java::ArrayList<Patch *> *patchList;

    // The light of all patches on light sources, useful for e.g. next event estimation in Monte Carlo raytracing etc.
    java::ArrayList<Patch *> *lightSourcePatchList;

    Scene();
    ~Scene();

    void print() const;

    /**
    Assigns the dense face indices and builds the face table and the face
    bounds. Called once, after the cluster hierarchy exists and before the
    scene query. A patch reachable from two geometries, or a patch of
    patchList that clusteredRootGeometry does not reach, is a fatal error.
    */
    void buildFaceTable();
    int getNumberOfFaces() const;
    Patch *getFace(int faceIndex) const;
    const FaceBoundsTable *getFaceBounds() const;

    /** The index buildSceneQuery uses; set while the scene is being built */
    void setAccelerationMethod(SceneAccelerationMethod method);
    SceneAccelerationMethod getAccelerationMethod() const;

    /**
    Builds the scene query over the face table with the acceleration method,
    and the scene's workspace for it. Called once, after buildFaceTable.
    */
    void buildSceneQuery();
    const SceneQuery *getSceneQuery() const;
    SceneQueryWorkspace *getSceneQueryWorkspace() const;
    // Per-face solver data: written by Potential::updateDirectPotential, read
    // by the importance-driven solvers
    DirectPotentialTable *getDirectPotentials() const;
    // Written by Potential::updateDirectVisibility, read by the importance-driven
    // stochastic radiosity
    FaceVisibilityTable *getFaceVisibility() const;
    // Written by the radiance methods after each step, read by the displays
    FaceColorTable *getFaceColors() const;
    // Filled by Radiance::setRadianceMethod, read by the radiance methods
    RadianceElementTable *getRadianceElements() const;

    /**
    Whether the camera changed since the last acceptCameraChange, which the
    view-dependent computations (direct importance) call when they have
    used the current view; true before the first call
    */
    bool isCameraChanged() const;
    void acceptCameraChange();

    /**
    Sets the near and far clipping distances of the camera from the bounds of
    the geometries projected onto its viewing direction, with 2% extra
    distance on both sides and fallbacks when the range is not in front of
    the eye; 0.1 and 10 when there is no geometry. Every software and
    hardware renderer needs these before rendering, including the ID renders
    of the importance computations, which run before any image is drawn.
    */
    static void fitCameraClippingPlanes(Camera *camera, const java::ArrayList<RpkGeometry *> *geometries, double epsilon);

    /** The radiometric summary of the patches; all zero until the scene builder sets it */
    const SceneRadiometry &getRadiometry() const;
    void setRadiometry(const SceneRadiometry &inRadiometry);
};

inline const SceneRadiometry &
Scene::getRadiometry() const {
    return radiometry;
}

inline void
Scene::setRadiometry(const SceneRadiometry &inRadiometry) {
    radiometry = inRadiometry;
}

inline RadianceElementTable *
Scene::getRadianceElements() const {
    return radianceElements;
}

inline FaceColorTable *
Scene::getFaceColors() const {
    return faceColors;
}

inline FaceVisibilityTable *
Scene::getFaceVisibility() const {
    return faceVisibility;
}

inline DirectPotentialTable *
Scene::getDirectPotentials() const {
    return directPotentials;
}

inline const FaceBoundsTable *
Scene::getFaceBounds() const {
    return faceBounds;
}

inline SceneAccelerationMethod
Scene::getAccelerationMethod() const {
    return accelerationMethod;
}

inline const SceneQuery *
Scene::getSceneQuery() const {
    return sceneQuery;
}

inline SceneQueryWorkspace *
Scene::getSceneQueryWorkspace() const {
    return sceneQueryWorkspace;
}

inline int
Scene::getNumberOfFaces() const {
    return numberOfFaces;
}

inline Patch *
Scene::getFace(const int faceIndex) const {
    return faceTable[faceIndex];
}

#endif
