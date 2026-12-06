#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __MGF_MATERIAL_ENTITY_SUPPORT__
#define __MGF_MATERIAL_ENTITY_SUPPORT__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/context/ColorContext.h"
#include "vsdk/toolkit/io/mgfBuilder/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"

class MgfMaterialEntitySupport {
    #define NUMBER_OF_SAMPLES 3

  private:
    static int materialLookup(const char *name, const ParseRuntimeContext *context);
    static void selectMaterial(int handle, ParseRuntimeContext *context);
    static bool clipGamut(double *rgb);
    static void mgfGetColor(ColorContext *cin, double intensity, ColorRgb *colorOut, ParseRuntimeContext *context, double epsilon);
    static void specSamples(const ColorRgb &col, double *rgb);
    static double colorMax(const ColorRgb &col);

  public:
    static int handleMaterialEntity(const ArrayList<String> &av, ParseRuntimeContext *context);
    static void initMaterialContextTables(ParseRuntimeContext *context);
    static bool mgfMaterialChanged(const MgfMaterialDefinition *material, const ParseRuntimeContext *context);
    static void mgfGetCurrentMaterial(bool allSurfacesSided, ParseRuntimeContext *context, double epsilon);
};

#endif
