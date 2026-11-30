#ifndef __MGF_ENTITY_HANDLER_ADAPTER__
#define __MGF_ENTITY_HANDLER_ADAPTER__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"
#include "vsdk/toolkit/io/context/EntityDispatchContext.h"

class MgfEntityHandlerAdapter final : public EntityDispatchContext {
  public:
    using HandlerFunction = int (*)(const java::ArrayList<java::String> &arguments, ParseRuntimeContext *context);

    MgfEntityHandlerAdapter(HandlerRoleContext handlerType, HandlerFunction handlerFunction);

    int handle(const java::ArrayList<java::String> &arguments, ParseContext *context) const override;
    HandlerRoleContext type() const override;

  private:
    HandlerRoleContext handlerType;
    HandlerFunction handlerFunction;
};

#endif
