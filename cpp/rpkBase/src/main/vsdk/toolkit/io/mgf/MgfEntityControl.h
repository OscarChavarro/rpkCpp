#ifndef __MGF_ENTITY_CONTROL__
#define __MGF_ENTITY_CONTROL__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/context/FilePositionContext.h"
#include "vsdk/toolkit/io/context/HandlerRoleContext.h"
#include "vsdk/toolkit/io/context/EntityDispatchContext.h"

class MgfEntityControl {
  public:
    static int mgfOpen(ReaderContext *readerContext, const char *functionCallback, ParseRuntimeContext *context);
    static void mgfClose(ParseRuntimeContext *context);
    static void doError(const char *errmsg, ParseRuntimeContext *context);
    static void doWarning(const char *errmsg, ParseRuntimeContext *context);
    static void mgfGetFilePosition(FilePositionContext *pos, ParseRuntimeContext *context);
    static int mgfGoToFilePosition(const FilePositionContext *pos, ParseRuntimeContext *context);
    static int mgfEntity(const java::String &name, const ParseRuntimeContext *context);
    static int mgfHandle(int entityIndex, const java::ArrayList<java::String> &arguments, ParseRuntimeContext *context);

  private:
    static const char *standardInputPath();
    static bool skipLines(java::InputStream *inputStream, int lineCount);
    static int mgfDefaultHandlerForUnknownEntities(const java::ArrayList<java::String> &arguments, const ParseRuntimeContext *context);
};

#include "vsdk/toolkit/io/context/TransformStackContext.h"

#endif
