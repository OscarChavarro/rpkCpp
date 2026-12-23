#ifndef __PIXEL_SAMPLER__
#define __PIXEL_SAMPLER__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"

class PixelSampler : public Sampler {
  private:
    double pixelX; // Viewport position of the upper left corner of the pixel
    double pixelY;

  public:
    // Sample : newNode gets filled, others may change
    virtual bool
    sample(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double x1,
        double x2,
        double epsilon,
        bool doRR = false,
        int flags = ScatteringComponent::SCATTERING_ALL);

    double
    evalPDF(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double epsilon,
        int flags = ScatteringComponent::SCATTERING_ALL,
        double *pdf = nullptr,
        double *pdfRR = nullptr) final;

    // Set pixel : sets the current pixel. This pixel will be sampled
    void SetPixel(const CameraRaySampler *defaultCamera, int nx, int ny, const CameraRaySampler *camera);
};

#endif

#endif
