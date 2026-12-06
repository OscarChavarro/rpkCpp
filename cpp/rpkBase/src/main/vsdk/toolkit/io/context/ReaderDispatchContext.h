#ifndef __READER_DISPATCH_CONTEXT__
#define __READER_DISPATCH_CONTEXT__

#include "java/lang/String.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/io/context/EntityTypeContext.h"
#include "vsdk/toolkit/io/context/EntityNamingContext.h"
#include "vsdk/toolkit/io/context/EntityDispatchContext.h"
#include "vsdk/toolkit/io/context/ParseErrorContext.h"
#include "vsdk/toolkit/io/context/ReaderContext.h"
#include "vsdk/toolkit/io/context/HandlerRoleContext.h"

class ReaderDispatchContext {
  private:
    static constexpr int TOTAL_MGF_HANDLER_TYPES = static_cast<int>(HandlerRoleContext::HANDLE_OBJECT) + 1;

    // Entity number of each name in entityNames, built once by the constructor
    java::HashMap<java::String, int> entityNumberByName;

    // Not copyable: declared, not defined
    ReaderDispatchContext(const ReaderDispatchContext &);
    ReaderDispatchContext &operator=(const ReaderDispatchContext &);

  public:
    char entityNames[TOTAL_NUMBER_OF_ENTITIES][EntityNamingContext::MGF_MAXIMUM_ENTITY_NAME_LENGTH];
    const char *errorCodeMessages[ParseErrorContext::MGF_NUMBER_OF_ERRORS];
    int nextFileContextId;
    ReaderContext *readerContext;
    EntityDispatchContext *handleCallbacks[TOTAL_NUMBER_OF_ENTITIES];
    EntityDispatchContext *supportCallbacks[TOTAL_NUMBER_OF_ENTITIES];
    EntityDispatchContext *handlerByType[TOTAL_MGF_HANDLER_TYPES];

    static constexpr int handlerTypeCount();

    ReaderDispatchContext();
    ~ReaderDispatchContext();

    // The entity number of a name, or -1 when it is not an MGF entity
    int entityNumber(const java::String &name) const;
};

constexpr int
ReaderDispatchContext::handlerTypeCount() {
    return TOTAL_MGF_HANDLER_TYPES;
}

#endif
