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
    /// OWN: top context, linked to the ones below; each one deleted in `pop`, also from the
    /// destructor.
    _MgfTransformContext *current;

    // Not copyable: declared, not defined
    _MgfTransformStack(const _MgfTransformStack &);
    _MgfTransformStack &operator=(const _MgfTransformStack &);

  public:
    _MgfTransformStack();
    ~_MgfTransformStack();

    // The innermost open transform, or NULL when there is none
    /// BORROW (return): top context of the stack, or null; valid until `pop`; never deleted by the
    /// caller.
    _MgfTransformContext *getCurrent() const;
    /// OWN: `transform`: ownership passes to this stack; deleted in `pop`.
    void push(_MgfTransformContext *transform);
    // Removes the innermost transform and deletes it
    void pop();

    // Cumulative argument count of a context and the enclosing ones
    /// BORROW: `transformRef`: valid during the call; never deleted here.
    static int argumentCountFor(const _MgfTransformContext *transformRef);
};

#endif
