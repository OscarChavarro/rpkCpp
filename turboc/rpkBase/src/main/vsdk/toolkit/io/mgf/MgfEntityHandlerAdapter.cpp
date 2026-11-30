#include "vsdk/toolkit/io/context/ParseErrorContext.h"
#include "vsdk/toolkit/io/mgf/MgfEntityHandlerAdapter.h"

MgfEntityHandlerAdapter::MgfEntityHandlerAdapter(
    const HandlerRoleContext handlerType,
    const HandlerFunction handlerFunction):
    handlerType(handlerType),
    handlerFunction(handlerFunction)
{
}

int
MgfEntityHandlerAdapter::handle(const ArrayList<String> &arguments, ParseContext *context) const {
    if ( handlerFunction == NULL ) {
        return MGF_OK;
    }
    return handlerFunction(arguments, ((ParseRuntimeContext *)(context)));
}

HandlerRoleContext
MgfEntityHandlerAdapter::type() const {
    return handlerType;
}
