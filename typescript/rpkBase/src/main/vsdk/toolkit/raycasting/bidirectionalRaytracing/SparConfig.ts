import type { Camera } from "../../scene/Camera";
import type { RadianceMethod } from "../../scene/RadianceMethod";
import type { RendererConfiguration } from "../../render/RendererConfiguration";
import { BidirectionalPathRaytracerConfig } from "./BidirectionalPathRaytracerConfig";
import { Spar } from "./Spar";

export class SparConfig {
  public baseConfig: BidirectionalPathRaytracerConfig | null;
  public leSpar: Spar | null;
  public ldSpar: Spar | null;

  // Needed to read out the radiance stored by the radiance method
  public radianceMethod: RadianceMethod | null;
  public camera: Camera | null;
  public rendererConfiguration: RendererConfiguration | null;
  public epsilon: number;

  public constructor() {
    this.baseConfig = null;
    this.leSpar = null;
    this.ldSpar = null;
    this.radianceMethod = null;
    this.camera = null;
    this.rendererConfiguration = null;
    this.epsilon = 0.0;
  }
}
