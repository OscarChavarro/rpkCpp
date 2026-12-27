#ifndef __RAY_TRACER__
#define __RAY_TRACER__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/render/ImageOutputTarget.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMappingContext.h"

/**
TODO: This should be converted on to the Raytracer interface for inheriting the current four
ray-tracers: RayMatter, RayCaster, BidirectionalPathRaytracer and StochasticRaytracer.
*/

class RayTracer {
  public:
    virtual ~RayTracer();

    virtual void defaults() = 0;
    virtual const char *getName() const = 0;

    // Initializes the current scene for raytracing computations.
    // Called when a new scene is loaded or when selecting a particular
    // raytracing algorithm
    virtual void initialize(const java::ArrayList<Patch *> *lightPatches) const = 0;

    // Raytrace the current scene as seen with the current camera. If 'ip'
    // is not a nullptr pointer, write the ray-traced image using the image output
    // handle pointed by 'ip'. smoothShading is passed to
    // RadianceMethod::getRadiance, backfaceCulling to the patch visibility
    // rendering of the ray casters
    virtual void
    execute(
        ImageOutputTarget *ip,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        bool smoothShading,
        bool backfaceCulling,
        double epsilon) const = 0;

    // Saves last ray-traced image in the file describe dby the image output handle
    virtual bool saveImage(ImageOutputTarget *imageOutputTarget) const = 0;

    // Terminate raytracing computations
    virtual void terminate() const = 0;

    // Whether the last `execute` gave a message instead of an image
    virtual bool hasFailed() const;

    // Whether `execute` reads the solution of a radiance method where the GPU
    // has it, so that RadianceMethod::readSolution is not needed before
    virtual bool usesDeviceSolution() const;

    static void
    rayTrace(
        const char *fileName,
        java::OutputStream *stream,
        int isPipe,
        const RayTracer *rayTracer,
        Scene *scene,
        RadianceMethod *radianceMethod,
        ToneMappingContext *toneMapOptions,
        bool smoothShading,
        bool backfaceCulling,
        double epsilon);
};

inline
RayTracer::~RayTracer() {
}

inline bool
RayTracer::hasFailed() const {
    return false;
}

inline bool
RayTracer::usesDeviceSolution() const {
    return false;
}

#endif
