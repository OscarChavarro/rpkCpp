#include "app/options/RenderOptions.h"

RenderOptions::RenderOptions():
    CommandLineOptionGroup("render", "Render options"),
    flatShading("flat-shading", "Flat shading, instead of Gouraud shading.", false, false),
    backfaceCulling("backface-culling", "Skip the faces that look away from the camera.", true, true),
    wires("wires", "Draw the edges of the patches.", false, false),
    wireColor("wire-color", "R G B", "Color of the edges of --wires.", ColorRgb(0.0, 0.0, 0.0))
{
    addOption(flatShading);
    addOption(backfaceCulling);
    addOption(wires);
    addOption(wireColor);
}

void
RenderOptions::applyTo(RpkConfiguration &configuration) const {
    if ( flatShading.getValue() ) {
        configuration.getRendererConfiguration()->setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    }
    if ( !backfaceCulling.getValue() ) {
        configuration.setBackfaceCulling(false);
    }
    if ( wires.getValue() ) {
        configuration.getRendererConfiguration()->setWires(true);
    }
    configuration.getRendererConfiguration()->setWireColor(wireColor.getValue());
}
