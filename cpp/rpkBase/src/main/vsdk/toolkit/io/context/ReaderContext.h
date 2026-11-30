#ifndef __READER_CONTEXT__
#define __READER_CONTEXT__

#include "java/io/InputStream.h"
#include "java/lang/String.h"

/**
State of one MGF input file while it is read; an included file pushes its own
context, whose prev is the enclosing one.
*/
class ReaderContext {
  public:
    static constexpr int MGF_MAXIMUM_INPUT_LINE_LENGTH = 4096;
    static constexpr int MGF_MAXIMUM_ARGUMENT_COUNT = (MGF_MAXIMUM_INPUT_LINE_LENGTH / 4);
    // Width of the file name field of the binary model format
    static constexpr int BINARY_FILE_NAME_FIELD_LENGTH = 96;

    java::String fileName;
    java::InputStream *inputStream; // stream pointer
    int fileContextId;
    java::String inputLine; // Current line, with its end of line character
    int lineNumber;
    char isPipe; // Flag indicating whether input comes from a pipe or a real file
    ReaderContext *prev; // Previous context

    ReaderContext();
};

#endif
