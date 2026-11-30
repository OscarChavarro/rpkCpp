#ifndef __MGF_OBJECT_NAME_SUPPORT__
#define __MGF_OBJECT_NAME_SUPPORT__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"

class MgfObjectNameSupport {
  public:
    static int handleObjectEntity(int argc, const char **argv, ParseRuntimeContext *context);
    static void mgfObjectNewSurface(ParseRuntimeContext *context);
    static void mgfObjectSurfaceDone(ParseRuntimeContext *context, double epsilon);
    static void mgfObjectFreeMemory(ParseRuntimeContext *context);

  private:
    static void disposeCurrentSurfaceLists(ParseRuntimeContext *context);
    static void pushCurrentGeometryList(ParseRuntimeContext *context);
    static void popCurrentGeometryList(ParseRuntimeContext *context);
    static int handleObject2Entity(int ac, const char **av, ParseRuntimeContext *context);
};

#endif
