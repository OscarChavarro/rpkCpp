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
    PersistenceElement *source;
    BOOLEAN ownsSource;
    int id;
    String inputLine;
    int lineNumber;
    ArrayList<String> keptLines;
    int firstKeptLineNumber; // Line number before the first kept line was read
    int nextKeptLine; // Kept line read next; the size of keptLines when reading the input
    int openArrays;
    _MgfInput *previous;

    // Not copyable: declared, not defined
    _MgfInput(const _MgfInput &);
    _MgfInput &operator=(const _MgfInput &);

    BOOLEAN readPhysicalLine(String *line);

  public:
    /**
    @param inSource the input, positioned at its start; deleted with this
    context when inOwnsSource
    */
    _MgfInput(const String &inFileName, PersistenceElement *inSource, BOOLEAN inOwnsSource, int inId, _MgfInput *inPrevious);
    ~_MgfInput();

    const String &getFileName() const;
    // Distinguishes the inputs read, also those read one after the other
    int getId() const;
    // Physical lines read so far
    int getLineNumber() const;
    // The current line: its physical lines, joined by '\n' when continued
    // with '\\', without the last end of line
    const String &getInputLine() const;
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
