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
    /// OWN: top input, linked to the ones below; each one deleted in `pop`, also from the
    /// destructor.
    _MgfInput *current;
    int lastInputId;
    /// BORROW: resolver of the caller of `MgfReader::read`, or null; must outlive the read; never
    /// deleted here.
    MgfIncludeResolver *includeResolverRef;

    // Not copyable: declared, not defined
    _MgfInputStack(const _MgfInputStack &);
    _MgfInputStack &operator=(const _MgfInputStack &);

  public:
    // @param inIncludeResolver opens the files of "i" entities (not owned); NULL when there is none
    /// BORROW: `inIncludeResolverRef`: resolver of the caller of `MgfReader::read`, or null; must
    /// outlive the read; never deleted here.
    explicit _MgfInputStack(MgfIncludeResolver *inIncludeResolverRef);
    ~_MgfInputStack();

    // The input being read, or NULL when there is none
    /// BORROW (return): top input of the stack, or null; valid until `pop`; never deleted by the
    /// caller.
    _MgfInput *getCurrent() const;
    /// BORROW (return): resolver of the caller of `MgfReader::read`, or null; never deleted here.
    MgfIncludeResolver *getIncludeResolver() const;

    // Reads the given input next, until it is popped, and then deletes it
    /// OWN: `source`: ownership passes to the new input, which deletes it when it is popped.
    void push(const String &fileName, PersistenceElement *source);
    // Reads the given input next, until it is popped
    /// BORROW: `sourceRef`: source of the caller; must stay valid until it is popped; never deleted
    /// here.
    void pushReference(const String &fileName, PersistenceElement *sourceRef);
    // Closes the current input; the one that included it is read again
    void pop();
};

#endif
