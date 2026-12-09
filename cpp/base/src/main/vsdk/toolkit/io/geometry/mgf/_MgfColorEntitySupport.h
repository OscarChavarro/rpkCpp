#ifndef __MGF_COLOR_ENTITY_SUPPORT__
#define __MGF_COLOR_ENTITY_SUPPORT__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfColorEntitySupport {
  public:
    static void initColorContextTables(_MgfReaderState *state);
    static int handleColorEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state);
};

#endif
