import type { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import type { RadianceMethod } from "../../scene/RadianceMethod";
import { BidirectionalPathRaytracerConfig } from "./BidirectionalPathRaytracerConfig";
import { Spar } from "./Spar";

export class SparConfig {
  public baseConfig: BidirectionalPathRaytracerConfig | null;
  public leSpar: Spar | null;
  public ldSpar: Spar | null;

  // Needed to read out the radiance stored by the radiance method
  public radianceMethod: RadianceMethod | null;
  public camera: CameraRaySampler | null;
  public smoothShading: boolean;
  public epsilon: number;

  public constructor() {
    this.baseConfig = null;
    this.leSpar = null;
    this.ldSpar = null;
    this.radianceMethod = null;
    this.camera = null;
    this.smoothShading = false;
    this.epsilon = 0.0;
  }
}
