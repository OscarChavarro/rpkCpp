#include "vsdk/toolkit/io/context/TransformScopeContext.h"

TransformScopeContext::TransformScopeContext():
    transformContext(NULL)
{
}

int
TransformScopeContext::argumentCountFor(const TransformStackContext *context) const {
    return context == NULL ? 0 : context->xac;
}

void
TransformScopeContext::freeTransformContext(TransformStackContext *context) const {
    if ( context == NULL ) {
        return;
    }
    if ( context->transformationArray != NULL ) {
        delete context->transformationArray;
    }
    delete context;
}
