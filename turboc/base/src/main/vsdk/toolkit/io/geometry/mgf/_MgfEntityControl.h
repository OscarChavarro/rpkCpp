#ifndef __MGF_ENTITY_CONTROL__
#define __MGF_ENTITY_CONTROL__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfEntityControl {
  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int mgfOpen(const String &includedName, _MgfReaderState *stateRef);
    /// BORROW: `errmsgRef`, `stateRef`: valid during the call; never deleted here.
    static void doError(const char *errmsgRef, _MgfReaderState *stateRef);
    /// BORROW: `errmsgRef`, `stateRef`: valid during the call; never deleted here.
    static void doWarning(const char *errmsgRef, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int mgfHandle(const ArrayList<String> &arguments, _MgfReaderState *stateRef);
};

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

#endif
