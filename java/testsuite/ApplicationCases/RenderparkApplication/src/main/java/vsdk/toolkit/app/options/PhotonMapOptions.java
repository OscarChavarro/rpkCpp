package vsdk.toolkit.app.options;

import vsdk.toolkit.common.commandLineOptions.ChoiceOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.LongOption;
import vsdk.toolkit.raycasting.photonMap.PhotonMapState;

/**
The options of the photon map method
*/
public class PhotonMapOptions extends CommandLineOptionGroup {
    private final FlagOption global;
    private final LongOption globalPaths;
    private final FlagOption globalPreirradiance;
    private final FlagOption caustic;
    private final LongOption causticPaths;
    private final FlagOption renderHits;
    private final IntegerOption globalReconstructionPhotons;
    private final IntegerOption causticReconstructionPhotons;
    private final IntegerOption importanceReconstructionPhotons;
    private final FlagOption kdTreeBalancing;

    public PhotonMapOptions(ChoiceOption radianceMethod, int photonMapValue) {
        super("photon-map", "Photon map options");
        global = new FlagOption("photon-map-global", "Build the global photon map.", true, true);
        globalPaths = new LongOption("photon-map-global-paths", "N",
            "Light paths of each iteration for the global map.", 10000L);
        globalPreirradiance = new FlagOption("photon-map-global-preirradiance",
            "Precompute the irradiance of the global map.", true, true);
        caustic = new FlagOption("photon-map-caustic", "Build the caustic photon map.", true, true);
        causticPaths = new LongOption("photon-map-caustic-paths", "N",
            "Light paths of each iteration for the caustic map.", 20000L);
        renderHits = new FlagOption("photon-map-render-hits", "Draw the photon hits in the image.", false, false);
        globalReconstructionPhotons = new IntegerOption("photon-map-global-reconstruction-photons", "N",
            "Photons of each radiance estimate from the global map.", 80);
        causticReconstructionPhotons = new IntegerOption("photon-map-caustic-reconstruction-photons", "N",
            "Photons of each radiance estimate from the caustic map.", 80);
        importanceReconstructionPhotons = new IntegerOption("photon-map-importance-reconstruction-photons", "N",
            "Photons of each estimate from the importance map.", 200);
        kdTreeBalancing = new FlagOption("photon-map-kd-tree-balancing", "Balance the kd-trees of the photon maps.",
            true, true);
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

    private static int toInt(boolean value) {
        return value ? 1 : 0;
    }

    /**
    Writes the options given into the state of the method
    */
    public void applyTo(PhotonMapState state) {
        if ( global.isGiven() ) {
            state.doGlobalMap = toInt(global.getValue());
        }
        if ( globalPaths.isGiven() ) {
            state.gPathsPerIteration = globalPaths.getValue();
        }
        if ( globalPreirradiance.isGiven() ) {
            state.precomputeGIrradiance = toInt(globalPreirradiance.getValue());
        }
        if ( caustic.isGiven() ) {
            state.doCausticMap = toInt(caustic.getValue());
        }
        if ( causticPaths.isGiven() ) {
            state.cPathsPerIteration = causticPaths.getValue();
        }
        if ( renderHits.isGiven() ) {
            state.renderImage = toInt(renderHits.getValue());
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
            state.balanceKDTree = toInt(kdTreeBalancing.getValue());
        }
    }
}
