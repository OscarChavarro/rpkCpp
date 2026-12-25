#ifndef __SCATTER_INFO__
#define __SCATTER_INFO__

#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"

/**
ScatterInfo includes information about different scattering properties for different bsdf components
This info is used during scattering, but also when weighting or reading storage decisions must be made
*/
class ScatterInfo {
  public:
    // The components under consideration
    int flags;
    // Spawning factor if no 'flags' bounce was made before
    int nrSamplesBefore;
    // Spawning factor after at least one 'flags' bounce
    int nrSamplesAfter;

    // Some utility functions

    // Were 'flags' last used in the bounce in 'node'
    bool
    DoneThisBounce(const SimpleRaytracingPathNode *node) const;

    // Were 'flags' used at some previous point in the path
    bool
    DoneSomePreviousBounce(const SimpleRaytracingPathNode *node) const;
};

inline bool
ScatterInfo::DoneThisBounce(const SimpleRaytracingPathNode *node) const {
    return (node->getUsedComponents() == flags);
}

inline bool
ScatterInfo::DoneSomePreviousBounce(const SimpleRaytracingPathNode *node) const {
    return ((node->getAccUsedComponents() & flags) == flags);
}

#endif
