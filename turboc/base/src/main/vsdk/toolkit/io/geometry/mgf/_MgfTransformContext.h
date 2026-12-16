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
    _MgfTransformArray *array;
    short argumentCount; // Arguments of this context and the enclosing ones
    _MgfTransform transform; // Cumulative transformation
    BOOLEAN reversed; // The transform mirrors: faces are reversed
    long id; // Unique transform id
    _MgfTransformContext *previous; // Enclosing transformation context

    // Not copyable: declared, not defined
    _MgfTransformContext(const _MgfTransformContext &);
    _MgfTransformContext &operator=(const _MgfTransformContext &);

  public:
    // @param inArray owned; NULL when the entity has no arrays
    _MgfTransformContext(const ArrayList<String> &inArguments, _MgfTransformArray *inArray, short inArgumentCount);
    ~_MgfTransformContext();

    const ArrayList<String> &getArguments() const;
    _MgfTransformArray *getArray() const;
    short getArgumentCount() const;

    const _MgfTransform &getTransform() const;
    BOOLEAN isReversed() const;
    long getId() const;
    void setTransform(const _MgfTransform &inTransform, BOOLEAN inReversed, long inId);

    _MgfTransformContext *getPrevious() const;
    void setPrevious(_MgfTransformContext *context);
};

#endif
