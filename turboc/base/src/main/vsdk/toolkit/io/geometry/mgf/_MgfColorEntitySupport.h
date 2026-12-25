#ifndef __MGF_COLOR_ENTITY_SUPPORT__
#define __MGF_COLOR_ENTITY_SUPPORT__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfColorEntitySupport {
  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void initColorContextTables(_MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleColorEntity(const ArrayList<String> &av, _MgfReaderState *stateRef);
};

#endif
