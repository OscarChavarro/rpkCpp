#ifndef __MGF_OBJECT_NAME_SUPPORT__
#define __MGF_OBJECT_NAME_SUPPORT__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"

class MgfObjectNameSupport {
  public:
    static void closeObjectsOpenAtEnd(ParseRuntimeContext *context);
    static int handleObjectEntity(const java::ArrayList<java::String> &argv, ParseRuntimeContext *context);
    static void mgfObjectNewSurface(ParseRuntimeContext *context);
    static void mgfObjectSurfaceDone(ParseRuntimeContext *context);
    static void mgfObjectFreeMemory(ParseRuntimeContext *context);

  private:
    static int handleObject2Entity(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
};

#endif
