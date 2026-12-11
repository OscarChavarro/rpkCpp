package vsdk.toolkit.app.options;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.commandLineOptions.ColorRgbOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.options.RpkConfiguration;

/**
How the radiance solution is drawn
*/
public class RenderOptions extends CommandLineOptionGroup {
    private final FlagOption flatShading;
    private final FlagOption backfaceCulling;
    private final FlagOption wires;
    private final ColorRgbOption wireColor;

    public RenderOptions() {
        super("render", "Render options");
        flatShading = new FlagOption("flat-shading", "Flat shading, instead of Gouraud shading.", false, false);
        backfaceCulling = new FlagOption("backface-culling", "Skip the faces that look away from the camera.", true,
            true);
        wires = new FlagOption("wires", "Draw the edges of the patches.", false, false);
        wireColor = new ColorRgbOption("wire-color", "R G B", "Color of the edges of --wires.",
            new ColorRgb(0.0, 0.0, 0.0));
        addOption(flatShading);
        addOption(backfaceCulling);
        addOption(wires);
        addOption(wireColor);
    }

    public void applyTo(RpkConfiguration configuration) {
        if ( flatShading.getValue() ) {
            configuration.getRendererConfiguration().setShadingType(RendererConfiguration.SHADING_TYPE_FLAT);
        }
        if ( !backfaceCulling.getValue() ) {
            configuration.setBackfaceCulling(false);
        }
        if ( wires.getValue() ) {
            configuration.getRendererConfiguration().setWires(true);
        }
        configuration.getRendererConfiguration().setWireColor(wireColor.getValue());
    }
}
