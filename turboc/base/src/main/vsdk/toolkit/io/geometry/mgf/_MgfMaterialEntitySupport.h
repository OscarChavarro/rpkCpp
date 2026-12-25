#ifndef __MGF_MATERIAL_ENTITY_SUPPORT__
#define __MGF_MATERIAL_ENTITY_SUPPORT__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfMaterialDefinition.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfMaterialEntitySupport {
  private:
    /// BORROW: `nameRef`, `stateRef`: valid during the call; never deleted here.
    static int materialLookup(const char *nameRef, const _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void selectMaterial(int handle, _MgfReaderState *stateRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readValue(const String &argument, double minimum, double maximum, double *valueRef);

  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleMaterialEntity(const ArrayList<String> &av, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void initMaterialContextTables(_MgfReaderState *stateRef);
    /// BORROW: `materialRef`, `stateRef`: valid during the call; never deleted here.
    static BOOLEAN mgfMaterialChanged(const MgfMaterialDefinition *materialRef, const _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void mgfGetCurrentMaterial(BOOLEAN allSurfacesSided, _MgfReaderState *stateRef);
};

#endif
