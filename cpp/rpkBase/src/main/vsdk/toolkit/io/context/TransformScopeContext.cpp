#include "vsdk/toolkit/io/context/TransformScopeContext.h"

TransformScopeContext::TransformScopeContext():
    transformContext(nullptr)
{
}

int
TransformScopeContext::argumentCountFor(const TransformStackContext *context) const {
    return context == nullptr ? 0 : context->xac;
}

void
TransformScopeContext::freeTransformContext(TransformStackContext *context) const {
    if ( context == nullptr ) {
        return;
    }
    if ( context->transformationArray != nullptr ) {
        delete context->transformationArray;
    }
    delete context;
}
