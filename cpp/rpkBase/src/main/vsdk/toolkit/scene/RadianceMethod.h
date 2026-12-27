#ifndef __RADIANCE_METHOD__
#define __RADIANCE_METHOD__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/Compound.h"
#include "vsdk/toolkit/environment/geometry/patchHierarchy/PatchSet.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/scene/RadianceHierarchyView.h"
#include "vsdk/toolkit/scene/RadianceMethodAlgorithm.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"


class RadianceMethod {
  public:
    RadianceMethodAlgorithm className;

    RadianceMethod();
    virtual ~RadianceMethod();

    virtual const char *getRadianceMethodName() const = 0;

    // Initializes the current scene for radiance computations. Called when a new
    // scene is loaded or when selecting a particular radiance algorithm
    virtual void initialize(Scene *scene, ToneMappingContext *toneMapOptions) = 0;

    // Does one step or iteration of the radiance computation, typically a unit
    // of computations after which the scene is to be redrawn. Returns TRUE when
    // done. backfaceCulling tells the methods that compute view importance
    // whether the patches seen from behind are visible
    virtual bool
    doStep(Scene *scene, bool backfaceCulling, double epsilon) = 0;

    // Terminates radiance computations on the current scene
    virtual void terminate(java::ArrayList<Patch *> *scenePatches) = 0;

    // Returns the radiance being emitted from the specified patch, at
    // the point with given (u,v) parameters and into the given direction.
    // smoothShading asks for the radiance interpolated over the element
    // (Gouraud) instead of the element's constant value, in the methods
    // that make that distinction
    virtual ColorRgb getRadiance(const CameraRaySampler *camera, const Patch *patch, double u, double v, Vector3Dd dir, bool smoothShading, double epsilon) const = 0;

    // Creates the top-level radiance element of the given patch (nullptr when the
    // method keeps no per-face data); the caller binds it in the scene's
    // RadianceElementTable
    virtual RpkElement *createPatchData(Patch *patch) = 0;

    // Destroys the patch's top-level radiance element, if the method created one;
    // the caller clears its binding in the scene's RadianceElementTable
    virtual void destroyPatchData(Patch *patch) = 0;

    // Returns a string with statistics information about the current run so far
    virtual char *getStats() const = 0;

    // Brings to the CPU a solution that only the GPU has, before its use
    // there: getRadiance, the colors of the faces and the hierarchy view give
    // an old one otherwise. Without such a solution, the default, it does nothing
    virtual void readSolution(const Scene *scene, const char *consumer);

    // Read-only view of the element hierarchy of the method, published with its
    // elements in the scene's RadianceElementTable, or nullptr (the default) when
    // the method gives none. Owned by the method
    virtual const RadianceHierarchyView *getHierarchyView() const;
};

#endif
