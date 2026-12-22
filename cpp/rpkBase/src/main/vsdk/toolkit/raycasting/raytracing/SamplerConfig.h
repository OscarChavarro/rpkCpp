/**
A configuration structure, that determines the sampling
procedure of a monte carlo ray tracing like algorithm
*/

#ifndef __SAMPLER_CONFIG__
#define __SAMPLER_CONFIG__

#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/raycasting/raytracing/Sampler.h"
#include "vsdk/toolkit/raycasting/raytracing/PixelSampler.h"
#include "vsdk/toolkit/raycasting/raytracing/SampleConnectionFlags.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

using CONNECT_FLAGS = int;

class SamplerConfig {
  public:
    Sampler *pointSampler;  // Samples first point
    Sampler *dirSampler; // Samples first direction
    SurfaceSampler *surfaceSampler; // Samples on surfaces
    NextEventSampler *neSampler; // Samples last point separately for next event

    bool m_useQMC;
    int m_qmcDepth;
    unsigned *m_qmcSeed;

    int minDepth;
    int maxDepth;

    void clearVars();
    void releaseVars();
    void init(bool useQMC = false, int maxD = 0);
    SamplerConfig();
    ~SamplerConfig();

    // TraceNode: trace a new node, given two random numbers
    // The correct sampler is chosen depending on the current
    // path depth.

    // nextNode is the next node to fill in.
    //   if nextNode = nullptr a new node is constructed and sampling
    //      starts with the point sampler.
    //   if nextNode != nullptr and nextNode->Previous() = nullptr then
    //      this is the first node and the point sampler is used first.
    //   if nextNode->Previous != nullptr then the depth of the previous
    //      node determines if the dirSampler (depth = 0) or the
    //      surfaceSampler is used (depth > 0)

    // RETURNS:
    //   if sampling ok: nextNode or a newly allocated node if nextNode == nullptr
    //   if sampling fails: nullptr

    SimpleRaytracingPathNode *
    traceNode(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        SimpleRaytracingPathNode *nextNode,
        double x1,
        double x2,
        int flags,
        double epsilon) const;

    // photonMapTracePath : Traces a path using the samplers in the class
    // New nodes are allocated if necessary. TraceNode is used
    // for sampling individual nodes.
    // The first filled in node is returned (==nextNode if nextNode != nullptr)

    SimpleRaytracingPathNode *
    tracePath(
        const CameraRaySampler *camera,
        const SceneQuery *sceneQuery,
        SceneQueryWorkspace *sceneSceneQueryWorkspace,
        RpkBackground *sceneBackground,
        SimpleRaytracingPathNode *nextNode,
        double epsilon,
        int flags = ScatteringComponent::SCATTERING_ALL);

    // Generate two random numbers. Depth needed for QMC sampling
    void getRand(int depth, double *x1, double *x2) const;

    static double
    pathNodeConnect(
        const CameraRaySampler *camera,
        SimpleRaytracingPathNode *nodeX,
        SimpleRaytracingPathNode *nodeY,
        SamplerConfig *eyeConfig,
        SamplerConfig *lightConfig,
        CONNECT_FLAGS flags,
        double epsilon,
        int bsdfFlagsE = ScatteringComponent::SCATTERING_ALL,
        int bsdfFlagsL = ScatteringComponent::SCATTERING_ALL,
        Vector3Dd *pDirEl = nullptr);
};

inline void
SamplerConfig::clearVars() {
    pointSampler = nullptr;
    dirSampler = nullptr;
    surfaceSampler = nullptr;
    neSampler = nullptr;
    m_qmcSeed = nullptr;
}

inline void
SamplerConfig::releaseVars() {
    if ( pointSampler ) {
        delete pointSampler;
        pointSampler = nullptr;
    }
    if ( dirSampler ) {
        delete dirSampler;
        dirSampler = nullptr;
    }
    if ( surfaceSampler ) {
        delete surfaceSampler;
        surfaceSampler = nullptr;
    }
    if ( neSampler ) {
        delete neSampler;
        neSampler = nullptr;
    }
    if ( m_qmcSeed ) {
        delete[] m_qmcSeed;
        m_qmcSeed = nullptr;
    }
}

inline SamplerConfig::SamplerConfig():
    pointSampler(), dirSampler(), surfaceSampler(), neSampler(), m_useQMC(), m_qmcDepth(), m_qmcSeed(),
    minDepth(), maxDepth()
{
    clearVars();
    init();
}

inline
SamplerConfig::~SamplerConfig() {
    if ( m_qmcSeed ) {
        delete[] m_qmcSeed;
    }
}

/**
pathNodeConnect : this is a flexible function for connecting
path nodes.

IN : 2 nodes are needed. nodeE and nodeL are going to be connected
     Visibility is NOT checked !

     nodeE must be the node in an EYE sub-path
     nodeL must be the node in a LIGHT sub-path

     config determines the samplers used to generate the paths.
     These samplers are needed for pdf evaluations

     Flags determine what needs to be computed. See the flag definitions

OUT : geometry factor is returned (not filled in cause it would overwrite
      other geometries !)
*/
#endif

#endif
