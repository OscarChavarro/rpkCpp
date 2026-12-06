#ifndef __ENTITY_DISPATCH_CONTEXT__
#define __ENTITY_DISPATCH_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/context/HandlerRoleContext.h"
#include "vsdk/toolkit/io/context/ParseContext.h"

/**
Handler of one MGF entity. The arguments are the words of the entity, the
entity name first; they are only valid during the call.
*/
class EntityDispatchContext {
  public:
    virtual int handle(const java::ArrayList<java::String> &arguments, ParseContext *context) const = 0;
    virtual HandlerRoleContext type() const = 0;
    virtual ~EntityDispatchContext();
};

inline
EntityDispatchContext::~EntityDispatchContext() {
}

#endif
