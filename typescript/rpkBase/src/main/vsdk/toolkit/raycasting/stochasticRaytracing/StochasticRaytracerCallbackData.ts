import { RendererConfiguration } from "../../material/RendererConfiguration";
import { RadianceMethod } from "../../scene/RadianceMethod";
import { StochasticRaytracingConfiguration } from "./StochasticRaytracingConfiguration";

export class StochasticRaytracerCallbackData {
  public constructor(
    public readonly config: StochasticRaytracingConfiguration,
    // Null in a worker of the parallel Random Walk final tracing, which
    // reads no stored radiance
    public readonly radianceMethod: RadianceMethod | null,
    public readonly renderOptions: RendererConfiguration
  ) {}
}
