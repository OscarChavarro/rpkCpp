/**
A sampler specifically designed for use with photon maps.
Specular materials are treated as Fresnel reflectors/refractors.

NO DIFFUSE OR GLOSSY TRANSMITTING SURFACES SUPPORTED YET!
*/

#ifndef __PHOTON_MAP_SAMPLER__
#define __PHOTON_MAP_SAMPLER__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/raytracing/BsdfSampler.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

class PhotonMapSampler final : public BsdfSampler {
  private:
    PhotonMap *m_photonMap; // To be used for importance sampling

    static double
    bsdfGeometricIOR(const PhongBidirectionalScatteringDistributionFunction *bsdf, double epsilon);

    static bool
    chooseFresnelDirection(
        SimpleRaytracingPathNode *thisNode,
        int flags,
        double x2,
        Vector3Dd *dir,
        double *pdfDir,
        ColorRgb *scatteringColor,
        bool *doCosInverse,
        double epsilon);

    bool
    fresnelSample(
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        Background *sceneBackground,
        const SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double x2,
        int flags,
        double epsilon);

    bool
    gdSample(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        Background *sceneBackground,
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double x1,
        double x2,
        int flags,
        double epsilon);

    // Randomly choose between 2 scattering components, using
    // scattered power as probabilities.
    // Returns true a component was chosen, false if absorbed
    static bool
    chooseComponent(
        int flags1,
        int flags2,
        const PhongBidirectionalScatteringDistributionFunction *bsdf,
        RpkRayHit *hit,
        bool doRR,
        double *x,
        double *probabilityDensityFunction,
        bool *chose1,
        double epsilon);

  public:
    PhotonMapSampler();

    // Sample : newNode gets filled, others may change
    // Return true if the node was filled in, false if path Ends
    // When path ends (absorption) the type of thisNode is adjusted to 'Ends'
    bool
    sample(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        Background *sceneBackground,
        SimpleRaytracingPathNode *prevNode,
        SimpleRaytracingPathNode *thisNode,
        SimpleRaytracingPathNode *newNode,
        double x1,
        double x2,
        double epsilon,
        bool doRR,
        int flags) final;
};

#endif

#endif
