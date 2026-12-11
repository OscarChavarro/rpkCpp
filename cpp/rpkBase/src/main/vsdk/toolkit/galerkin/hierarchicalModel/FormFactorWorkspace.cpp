#include "vsdk/toolkit/galerkin/hierarchicalModel/FormFactorWorkspace.h"

// Definition of the constant, needed when it is bound to a reference (C++11)
constexpr int FormFactorWorkspace::MAXIMUM_CUBATURE_NODES;

FormFactorWorkspace::FormFactorWorkspace(RenderRayStatistics *inShadowStatistics):
    lastReceiver(nullptr),
    lastSource(nullptr),
    receiverCubatureRule(nullptr),
    sourceCubatureRule(nullptr),
    receiverNodes(),
    sourceNodes(),
    kernel(),
    maximumKernelValue(0.0),
    visibilityCount(0),
    shadowStatistics(inShadowStatistics),
    deferredNodesTooClose(nullptr)
{
    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        for ( int j = 0; j < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; j++ ) {
            kernel[i][j] = 0.0;
        }
    }
}
