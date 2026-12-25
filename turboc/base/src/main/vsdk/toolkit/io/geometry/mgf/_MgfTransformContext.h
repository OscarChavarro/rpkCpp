#ifndef __MGF_TRANSFORM_CONTEXT__
#define __MGF_TRANSFORM_CONTEXT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArray.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransform.h"

/**
An open "xf" entity: its arguments, its arrays (owned) and the cumulative
transform of it and the enclosing ones
*/
class _MgfTransformContext {
  private:
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    ArrayList<String> arguments;
    /// OWN: deleted in `_MgfTransformContext::~_MgfTransformContext`.
    _MgfTransformArray *array;
    short argumentCount; // Arguments of this context and the enclosing ones
    _MgfTransform transform; // Cumulative transformation
    BOOLEAN reversed; // The transform mirrors: faces are reversed
    long id; // Unique transform id
    /// ARENA: context below in the `_MgfTransformStack`; deleted by the stack when popped.
    _MgfTransformContext *previousRef; // Enclosing transformation context

    // Not copyable: declared, not defined
    _MgfTransformContext(const _MgfTransformContext &);
    _MgfTransformContext &operator=(const _MgfTransformContext &);

  public:
    // @param inArray owned; NULL when the entity has no arrays
    /// OWN: `inArray`: ownership passes to this context, which deletes it in the destructor; null
    /// without array.
    _MgfTransformContext(const ArrayList<String> &inArguments, _MgfTransformArray *inArray, short inArgumentCount);
    ~_MgfTransformContext();

    const ArrayList<String> &getArguments() const;
    /// BORROW (return): attribute of this context, or null; valid while it lives; never deleted by
    /// the caller.
    _MgfTransformArray *getArray() const;
    short getArgumentCount() const;

    const _MgfTransform &getTransform() const;
    BOOLEAN isReversed() const;
    long getId() const;
    void setTransform(const _MgfTransform &inTransform, BOOLEAN inReversed, long inId);

    /// ARENA (return): context below in the `_MgfTransformStack`, or null; deleted by the stack
    /// when popped.
    _MgfTransformContext *getPrevious() const;
    /// ARENA: `contextRef`: context below in the `_MgfTransformStack`, or null; deleted by the
    /// stack when popped.
    void setPrevious(_MgfTransformContext *contextRef);
};

#endif
