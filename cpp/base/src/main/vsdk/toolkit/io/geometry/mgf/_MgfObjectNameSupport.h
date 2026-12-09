#ifndef __MGF_OBJECT_NAME_SUPPORT__
#define __MGF_OBJECT_NAME_SUPPORT__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfObjectNameSupport {
  private:
    static int handleObject2Entity(const java::ArrayList<java::String> &av, _MgfReaderState *state);

  public:
    static void closeObjectsOpenAtEnd(_MgfReaderState *state);
    static int handleObjectEntity(const java::ArrayList<java::String> &argv, _MgfReaderState *state);
    static void mgfObjectNewSurface(_MgfReaderState *state);
    static void mgfObjectSurfaceDone(_MgfReaderState *state);
};

#endif
