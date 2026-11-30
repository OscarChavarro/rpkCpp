#ifndef __TRANSFORM_STACK_CONTEXT__
#define __TRANSFORM_STACK_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/io/context/TransformSequenceContext.h"
#include "vsdk/toolkit/io/context/TransformContext.h"

class TransformStackContext {
  public:
    long xid; // Unique transform id
    short xac; // Context argument count
    short rev; // Boolean true if vertices reversed
    TransformContext xf; // Cumulative transformation
    TransformSequenceContext *transformationArray;
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    java::ArrayList<java::String> arguments;
    TransformStackContext *prev; // Previous transformation context

    TransformStackContext() :
        xid(),
        xac(),
        rev(),
        xf(),
        transformationArray(),
        arguments(),
        prev()
    {};
};

#endif
