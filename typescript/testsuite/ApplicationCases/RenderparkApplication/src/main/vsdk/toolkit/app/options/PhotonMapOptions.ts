import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { LongOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/LongOption";
import { PhotonMapState } from "rpk-base/dist/vsdk/toolkit/raycasting/photonMap/PhotonMapState";

/**
The options of --radiance-method photon-map
*/
export class PhotonMapOptions extends CommandLineOptionGroup {
  private readonly global: FlagOption;
  private readonly globalPaths: LongOption;
  private readonly globalPreirradiance: FlagOption;
  private readonly caustic: FlagOption;
  private readonly causticPaths: LongOption;
  private readonly renderHits: FlagOption;
  private readonly globalReconstructionPhotons: IntegerOption;
  private readonly causticReconstructionPhotons: IntegerOption;
  private readonly importanceReconstructionPhotons: IntegerOption;
  private readonly kdTreeBalancing: FlagOption;

  public constructor(radianceMethod: ChoiceOption, photonMapValue: number) {
    super("photon-map", "Photon map options");
    this.global = new FlagOption("photon-map-global", "Build the global photon map.", true, true);
    this.globalPaths = new LongOption("photon-map-global-paths", "N",
      "Light paths of each iteration for the global map.", 10000n);
    this.globalPreirradiance = new FlagOption("photon-map-global-preirradiance",
      "Precompute the irradiance of the global map.", true, true);
    this.caustic = new FlagOption("photon-map-caustic", "Build the caustic photon map.", true, true);
    this.causticPaths = new LongOption("photon-map-caustic-paths", "N",
      "Light paths of each iteration for the caustic map.", 20000n);
    this.renderHits = new FlagOption("photon-map-render-hits", "Draw the photon hits in the image.", false, false);
    this.globalReconstructionPhotons = new IntegerOption("photon-map-global-reconstruction-photons", "N",
      "Photons of each radiance estimate from the global map.", 80);
    this.causticReconstructionPhotons = new IntegerOption("photon-map-caustic-reconstruction-photons", "N",
      "Photons of each radiance estimate from the caustic map.", 80);
    this.importanceReconstructionPhotons = new IntegerOption("photon-map-importance-reconstruction-photons", "N",
      "Photons of each estimate from the importance map.", 200);
    this.kdTreeBalancing = new FlagOption("photon-map-kd-tree-balancing", "Balance the kd-trees of the photon maps.",
      true, true);
    this.globalPaths.setMinimum(0n);
    this.causticPaths.setMinimum(0n);
    this.globalReconstructionPhotons.setMinimum(1);
    this.causticReconstructionPhotons.setMinimum(1);
    this.importanceReconstructionPhotons.setMinimum(1);
    this.addOption(this.global);
    this.addOption(this.globalPaths);
    this.addOption(this.globalPreirradiance);
    this.addOption(this.caustic);
    this.addOption(this.causticPaths);
    this.addOption(this.renderHits);
    this.addOption(this.globalReconstructionPhotons);
    this.addOption(this.causticReconstructionPhotons);
    this.addOption(this.importanceReconstructionPhotons);
    this.addOption(this.kdTreeBalancing);
    this.setRequirement(radianceMethod, photonMapValue);
  }

  /**
  Writes the options given into the state of the method; the numbers of
  paths are `long`s of the command line, kept as the numbers of the state
  */
  public applyTo(state: PhotonMapState): void {
    if (this.global.isGiven()) {
      state.doGlobalMap = this.global.getValue() ? 1 : 0;
    }
    if (this.globalPaths.isGiven()) {
      state.gPathsPerIteration = Number(this.globalPaths.getValue());
    }
    if (this.globalPreirradiance.isGiven()) {
      state.precomputeGIrradiance = this.globalPreirradiance.getValue() ? 1 : 0;
    }
    if (this.caustic.isGiven()) {
      state.doCausticMap = this.caustic.getValue() ? 1 : 0;
    }
    if (this.causticPaths.isGiven()) {
      state.cPathsPerIteration = Number(this.causticPaths.getValue());
    }
    if (this.renderHits.isGiven()) {
      state.renderImage = this.renderHits.getValue() ? 1 : 0;
    }
    if (this.globalReconstructionPhotons.isGiven()) {
      state.reconGPhotons = this.globalReconstructionPhotons.getValue();
    }
    if (this.causticReconstructionPhotons.isGiven()) {
      state.reconCPhotons = this.causticReconstructionPhotons.getValue();
    }
    if (this.importanceReconstructionPhotons.isGiven()) {
      state.reconIPhotons = this.importanceReconstructionPhotons.getValue();
    }
    if (this.kdTreeBalancing.isGiven()) {
      state.balanceKDTree = this.kdTreeBalancing.getValue() ? 1 : 0;
    }
  }
}
