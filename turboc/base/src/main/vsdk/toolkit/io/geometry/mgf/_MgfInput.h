#ifndef __MGF_INPUT__
#define __MGF_INPUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

/**
State of one MGF input while it is read; an included file pushes its own,
whose previous is the enclosing one.

While an "xf -a" array is open, the physical lines read after its start are
kept, so that the array body is read again from memory: any input works,
including one that can not seek.
*/
class _MgfInput {
  private:
    String fileName;
    /// OWN: source of an included file; closed and deleted in the destructor; null for the main
    /// input.
    PersistenceElement *ownedSource;
    /// The source that is read.
    /// BORROW: `ownedSource` or source of the caller of `MgfReader::read`; may be null; must outlive
    /// this input; never deleted through this pointer.
    PersistenceElement *sourceRef;
    int id;
    String inputLine;
    int lineNumber;
    ArrayList<String> keptLines;
    int firstKeptLineNumber; // Line number before the first kept line was read
    int nextKeptLine; // Kept line read next; the size of keptLines when reading the input
    int openArrays;
    /// ARENA: input below in the `_MgfInputStack`; deleted by the stack when popped.
    _MgfInput *previousRef;

    // Not copyable: declared, not defined
    _MgfInput(const _MgfInput &);
    _MgfInput &operator=(const _MgfInput &);

    /// BORROW: `lineRef`: valid during the call; never deleted here.
    BOOLEAN readPhysicalLine(String *lineRef);

  public:
    /**
    @param inOwnedSource the input, positioned at its start, when this context
    deletes it; or null
    @param inSourceRef the input, positioned at its start; the same as
    inOwnedSource when it is not null
    */
    /// OWN: `inOwnedSource`: ownership passes to this input; may be null.
    /// BORROW: `inSourceRef`: kept in attribute `sourceRef` (see its owner); never deleted here.
    /// ARENA: `inPreviousRef`: input below in the `_MgfInputStack`, or null; deleted by the stack
    /// when popped.
    _MgfInput(const String &inFileName, PersistenceElement *inOwnedSource, PersistenceElement *inSourceRef, int inId, _MgfInput *inPreviousRef);
    ~_MgfInput();

    const String &getFileName() const;
    // Distinguishes the inputs read, also those read one after the other
    int getId() const;
    // Physical lines read so far
    int getLineNumber() const;
    // The current line: its physical lines, joined by '\n' when continued
    // with '\\', without the last end of line
    const String &getInputLine() const;
    /// ARENA (return): input below in the `_MgfInputStack`, or null; deleted by the stack when
    /// popped.
    _MgfInput *getPrevious() const;

    // False at the end of the input
    BOOLEAN readNextLine();

    // An array starts after the current line: its lines are kept from here
    void beginArray();
    // Reads again from the line after the given one; MGF_OK or MGF_ERROR_FILE_SEEK_ERROR
    int rewindTo(int inLineNumber);
    // An array started by beginArray has ended
    void endArray();
};

#endif
