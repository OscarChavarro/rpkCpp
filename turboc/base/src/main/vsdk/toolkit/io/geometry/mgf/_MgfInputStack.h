#ifndef __MGF_INPUT_STACK__
#define __MGF_INPUT_STACK__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInput.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"

/**
The inputs being read: the scene and the files it includes, innermost
current. Each input gets an id of its own.
*/
class _MgfInputStack {
  private:
    _MgfInput *current;
    int lastInputId;
    MgfIncludeResolver *includeResolver;

    // Not copyable: declared, not defined
    _MgfInputStack(const _MgfInputStack &);
    _MgfInputStack &operator=(const _MgfInputStack &);

  public:
    // @param inIncludeResolver opens the files of "i" entities (not owned); NULL when there is none
    explicit _MgfInputStack(MgfIncludeResolver *inIncludeResolver);
    ~_MgfInputStack();

    // The input being read, or NULL when there is none
    _MgfInput *getCurrent() const;
    MgfIncludeResolver *getIncludeResolver() const;

    // Reads the given input next, until it is popped
    void push(const String &fileName, PersistenceElement *source, BOOLEAN ownsSource);
    // Closes the current input; the one that included it is read again
    void pop();
};

#endif
