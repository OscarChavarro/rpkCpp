#ifdef RAYTRACING_ENABLED

#include "app/options/PhotonMapOptions.h"

PhotonMapOptions::PhotonMapOptions(const ChoiceOption &radianceMethod, int photonMapValue):
    CommandLineOptionGroup("photon-map", "Photon map options"),
    global("photon-map-global", "Build the global photon map.", true, true),
    globalPaths("photon-map-global-paths", "N", "Light paths of each iteration for the global map.", 10000L),
    globalPreirradiance("photon-map-global-preirradiance", "Precompute the irradiance of the global map.", true,
        true),
    caustic("photon-map-caustic", "Build the caustic photon map.", true, true),
    causticPaths("photon-map-caustic-paths", "N", "Light paths of each iteration for the caustic map.", 20000L),
    renderHits("photon-map-render-hits", "Draw the photon hits in the image.", false, false),
    globalReconstructionPhotons("photon-map-global-reconstruction-photons", "N", "Photons of each radiance "
        "estimate from the global map.", 80),
    causticReconstructionPhotons("photon-map-caustic-reconstruction-photons", "N", "Photons of each radiance "
        "estimate from the caustic map.", 80),
    importanceReconstructionPhotons("photon-map-importance-reconstruction-photons", "N", "Photons of each "
        "estimate from the importance map.", 200),
    kdTreeBalancing("photon-map-kd-tree-balancing", "Balance the kd-trees of the photon maps.", true, true)
{
    globalPaths.setMinimum(0L);
    causticPaths.setMinimum(0L);
    globalReconstructionPhotons.setMinimum(1);
    causticReconstructionPhotons.setMinimum(1);
    importanceReconstructionPhotons.setMinimum(1);
    addOption(global);
    addOption(globalPaths);
    addOption(globalPreirradiance);
    addOption(caustic);
    addOption(causticPaths);
    addOption(renderHits);
    addOption(globalReconstructionPhotons);
    addOption(causticReconstructionPhotons);
    addOption(importanceReconstructionPhotons);
    addOption(kdTreeBalancing);
    setRequirement(radianceMethod, photonMapValue);
}

void
PhotonMapOptions::applyTo(PhotonMapState &state) const {
    if ( global.isGiven() ) {
        state.doGlobalMap = global.getValue();
    }
    if ( globalPaths.isGiven() ) {
        state.gPathsPerIteration = globalPaths.getValue();
    }
    if ( globalPreirradiance.isGiven() ) {
        state.precomputeGIrradiance = globalPreirradiance.getValue();
    }
    if ( caustic.isGiven() ) {
        state.doCausticMap = caustic.getValue();
    }
    if ( causticPaths.isGiven() ) {
        state.cPathsPerIteration = causticPaths.getValue();
    }
    if ( renderHits.isGiven() ) {
        state.renderImage = renderHits.getValue();
    }
    if ( globalReconstructionPhotons.isGiven() ) {
        state.reconGPhotons = globalReconstructionPhotons.getValue();
    }
    if ( causticReconstructionPhotons.isGiven() ) {
        state.reconCPhotons = causticReconstructionPhotons.getValue();
    }
    if ( importanceReconstructionPhotons.isGiven() ) {
        state.reconIPhotons = importanceReconstructionPhotons.getValue();
    }
    if ( kdTreeBalancing.isGiven() ) {
        state.balanceKDTree = kdTreeBalancing.getValue();
    }
}

#endif
