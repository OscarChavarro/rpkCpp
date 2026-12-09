#ifndef __MGF_MATERIAL_ENTITY_SUPPORT__
#define __MGF_MATERIAL_ENTITY_SUPPORT__

#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfMaterialEntitySupport {
  private:
    static int materialLookup(const char *name, const _MgfReaderState *state);
    static void selectMaterial(int handle, _MgfReaderState *state);
    static int readValue(const java::String &argument, double minimum, double maximum, double *value);

  public:
    static int handleMaterialEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state);
    static void initMaterialContextTables(_MgfReaderState *state);
    static bool mgfMaterialChanged(const MgfMaterialDefinition *material, const _MgfReaderState *state);
    static void mgfGetCurrentMaterial(bool allSurfacesSided, _MgfReaderState *state);
};

#endif
