#ifndef __TRANSFORM_SCOPE_CONTEXT__
#define __TRANSFORM_SCOPE_CONTEXT__

#include "vsdk/toolkit/io/context/TransformStackContext.h"

/**
The stack of open "xf" transforms: transformContext is the innermost one,
each context owns its arguments and its array, and prev links the
enclosing ones.
*/
class TransformScopeContext {
  private:

    // Not copyable: declared, not defined
    TransformScopeContext(const TransformScopeContext &);
    TransformScopeContext &operator=(const TransformScopeContext &);

  public:
    TransformStackContext *transformContext;

    TransformScopeContext();

    // Cumulative argument count of a context and the enclosing ones
    int argumentCountFor(const TransformStackContext *context) const;
    void freeTransformContext(TransformStackContext *context) const;
};

#endif
