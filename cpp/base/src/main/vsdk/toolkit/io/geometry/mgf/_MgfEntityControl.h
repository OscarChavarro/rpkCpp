#ifndef __MGF_ENTITY_CONTROL__
#define __MGF_ENTITY_CONTROL__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfEntityControl {
  public:
    static int mgfOpen(const java::String &includedName, _MgfReaderState *state);
    static void doError(const char *errmsg, _MgfReaderState *state);
    static void doWarning(const char *errmsg, _MgfReaderState *state);
    static int mgfHandle(const java::ArrayList<java::String> &arguments, _MgfReaderState *state);
};

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

#endif
