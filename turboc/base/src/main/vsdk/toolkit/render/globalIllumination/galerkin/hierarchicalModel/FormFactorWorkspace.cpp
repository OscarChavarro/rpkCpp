#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

// Definition of the constant, needed when it is bound to a reference (C++11)
const int FormFactorWorkspace::MAXIMUM_CUBATURE_NODES;

FormFactorWorkspace::FormFactorWorkspace(RenderRayStatistics *inShadowStatistics):
    lastReceiver(NULL),
    lastSource(NULL),
    receiverCubatureRule(NULL),
    sourceCubatureRule(NULL),
    receiverNodes(),
    sourceNodes(),
    kernel(),
    maximumKernelValue(0.0),
    visibilityCount(0),
    shadowStatistics(inShadowStatistics)
{
    for ( int i = 0; i < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; i++ ) {
        for ( int j = 0; j < FormFactorWorkspace::MAXIMUM_CUBATURE_NODES; j++ ) {
            kernel[i][j] = 0.0;
        }
    }
}
