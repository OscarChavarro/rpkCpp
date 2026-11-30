#ifndef __RADIANCE_METHOD__
#define __RADIANCE_METHOD__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/skin/Compound.h"
#include "vsdk/toolkit/skin/PatchSet.h"
#include "vsdk/toolkit/scene/Camera.h"
#include "vsdk/toolkit/scene/RadianceMethodAlgorithm.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/tonemap/ToneMappingContext.h"

class RadianceMethod {
  public:
    RadianceMethodAlgorithm className;

    RadianceMethod();
    virtual ~RadianceMethod();

    virtual const char *getRadianceMethodName() const = 0;

    // A function to parse command line arguments for the method
    virtual void parseOptions(int *argc, char **argv) = 0;

    // Initializes the current scene for radiance computations. Called when a new
    // scene is loaded or when selecting a particular radiance algorithm
    virtual void initialize(Scene *scene, ToneMappingContext *toneMapOptions) = 0;

    // Does one step or iteration of the radiance computation, typically a unit
    // of computations after which the scene is to be redrawn. Returns TRUE when
    // done
    virtual bool
    doStep(Scene *scene, RendererConfiguration *renderOptions, double epsilon) = 0;

    // Terminates radiance computations on the current scene
    virtual void terminate(java::ArrayList<Patch *> *scenePatches) = 0;

    // Returns the radiance being emitted from the specified patch, at
    // the point with given (u,v) parameters and into the given direction
    virtual ColorRgb getRadiance(Camera *camera, const Patch *patch, double u, double v, Vector3Dd dir, const RendererConfiguration *renderOptions, double epsilon) const = 0;

    // Creates the top-level radiance element of the given patch (nullptr when the
    // method keeps no per-face data); the caller binds it in the scene's
    // RadianceElementTable
    virtual Element *createPatchData(Patch *patch) = 0;

    // Destroys the patch's top-level radiance element, if the method created one;
    // the caller clears its binding in the scene's RadianceElementTable
    virtual void destroyPatchData(Patch *patch) = 0;

    // Returns a string with statistics information about the current run so far
    virtual char *getStats() const = 0;

    // If defined, this routine will save the current model in VRML format.
    // If not defined, the default method implemented in write vrml.[ch] will
    // be used
    virtual void
    writeVRML(
        const Camera *camera,
        java::OutputStream *outputStream,
        const RendererConfiguration *renderOptions,
        double epsilon) const = 0;
};

#endif
