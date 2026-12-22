import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { ColorRgbOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ColorRgbOption";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";
import { RendererConfiguration } from "@vitral/base/vsdk/toolkit/environment/material/RendererConfiguration";
import { RpkConfiguration } from "rpk-base/dist/vsdk/toolkit/options/RpkConfiguration";

/**
How the radiance solution is drawn
*/
export class RenderOptions extends CommandLineOptionGroup {
  private readonly flatShading: FlagOption;
  private readonly backfaceCulling: FlagOption;
  private readonly wires: FlagOption;
  private readonly wireColor: ColorRgbOption;

  public constructor() {
    super("render", "Render options");
    this.flatShading = new FlagOption("flat-shading", "Flat shading, instead of Gouraud shading.", false, false);
    this.backfaceCulling = new FlagOption("backface-culling", "Skip the faces that look away from the camera.",
      true, true);
    this.wires = new FlagOption("wires", "Draw the edges of the patches.", false, false);
    this.wireColor = new ColorRgbOption("wire-color", "R G B", "Color of the edges of --wires.",
      new ColorRgb(0.0, 0.0, 0.0));
    this.addOption(this.flatShading);
    this.addOption(this.backfaceCulling);
    this.addOption(this.wires);
    this.addOption(this.wireColor);
  }

  public applyTo(configuration: RpkConfiguration): void {
    if (this.flatShading.getValue()) {
      configuration.getRendererConfiguration().setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
    }
    if (!this.backfaceCulling.getValue()) {
      configuration.setBackfaceCulling(false);
    }
    if (this.wires.getValue()) {
      configuration.getRendererConfiguration().setWires(true);
    }
    configuration.getRendererConfiguration().setWireColor(this.wireColor.getValue());
  }
}
