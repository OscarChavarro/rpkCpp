#ifndef __MGF_TRANSFORM_STACK__
#define __MGF_TRANSFORM_STACK__

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

/**
The stack of open "xf" transforms: the current one is the innermost, each
context owns its arguments and its array, and prev links the enclosing
ones.
*/
class _MgfTransformStack {
  private:
    _MgfTransformContext *current;

    // Not copyable: declared, not defined
    _MgfTransformStack(const _MgfTransformStack &);
    _MgfTransformStack &operator=(const _MgfTransformStack &);

  public:
    _MgfTransformStack();
    ~_MgfTransformStack();

    // The innermost open transform, or nullptr when there is none
    _MgfTransformContext *getCurrent() const;
    void push(_MgfTransformContext *transform);
    // Removes the innermost transform and deletes it
    void pop();

    // Cumulative argument count of a context and the enclosing ones
    static int argumentCountFor(const _MgfTransformContext *transform);
};

#endif
