#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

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
    enum{
        MGF_MAXIMUM_INPUT_LINE_LENGTH = 4096,
        MGF_MAXIMUM_ARGUMENT_COUNT = (MGF_MAXIMUM_INPUT_LINE_LENGTH / 4)
    };
    // Width of the file name field of the binary model format
    static const int BINARY_FILE_NAME_FIELD_LENGTH = 96;

    String fileName;
    InputStream *inputStream; // stream pointer
    int fileContextId;
    String inputLine; // Current line, with its end of line character
    int lineNumber;
    char isPipe; // Flag indicating whether input comes from a pipe or a real file
    ReaderContext *prev; // Previous context

    ReaderContext();
};

#endif
