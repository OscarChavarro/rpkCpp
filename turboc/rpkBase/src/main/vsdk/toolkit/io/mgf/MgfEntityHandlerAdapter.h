#ifndef __MGF_ENTITY_HANDLER_ADAPTER__
#define __MGF_ENTITY_HANDLER_ADAPTER__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/context/EntityDispatchContext.h"

class MgfEntityHandlerAdapter: public EntityDispatchContext{
  private:
    typedef int (*HandlerFunction)(const ArrayList<String> &arguments, ParseRuntimeContext *context);
    HandlerRoleContext handlerType;
    HandlerFunction handlerFunction;

  public:

    MgfEntityHandlerAdapter(HandlerRoleContext handlerType, HandlerFunction handlerFunction);

    int handle(const ArrayList<String> &arguments, ParseContext *context) const;
    HandlerRoleContext type() const;
};

#endif
