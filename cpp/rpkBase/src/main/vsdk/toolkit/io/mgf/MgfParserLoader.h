#ifndef __MGF_PARSER_LOADER__
#define __MGF_PARSER_LOADER__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/context/ParseSnapshotContext.h"
#include "vsdk/toolkit/io/context/EntityDispatchContext.h"
#include "vsdk/toolkit/io/context/HandlerRoleContext.h"

class MgfParserLoader {
  public:
    static ParseSnapshotContext *readMgf(const char *filename, ParseRuntimeContext *context, double epsilon);
    static void mgfFreeMemory(ParseRuntimeContext *context);

  private:
    static int readInputLine(java::InputStream *inputStream, char *readBuffer, int maxLength);
    static int mgfReadNextLine(const ParseRuntimeContext *context);
    static int mgfParseCurrentLine(ParseRuntimeContext *context);
    static void mgfClear(ParseRuntimeContext *context);
    static void mgfSetNrQuartCircDivs(int divs);
    static void mgfSetMonochrome(bool yesno, ParseRuntimeContext *context);
    static int mgfDiscardUnNeededEntity(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static int mgfPutCSpec(ParseRuntimeContext *context);
    static int mgfPutCxy(ParseRuntimeContext *context);
    static int mgfECSpec(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static int mgfECMix(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static int mgfColorTemperature(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static int handleIncludedFile(const java::ArrayList<java::String> &av, ParseRuntimeContext *context);
    static void ensureSessionHandlerRegistry(ParseRuntimeContext *context);
    static EntityDispatchContext *mgfHandlerFromType(ParseRuntimeContext *context, HandlerRoleContext handlerType);
    static bool mgfHandlerMatches(const EntityDispatchContext *handler, HandlerRoleContext handlerType);
    static void mgfAlternativeInit(EntityDispatchContext *handleCallbacks[TOTAL_NUMBER_OF_ENTITIES], ParseRuntimeContext *context);
    static void initMgf(ParseRuntimeContext *context);
    static ParseSnapshotContext *mgfBuildModel(ParseRuntimeContext *context);
};

#endif
