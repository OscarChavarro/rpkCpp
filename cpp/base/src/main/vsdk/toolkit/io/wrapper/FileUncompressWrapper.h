#ifndef __FILE_UNCOMPRESS_WRAPPER__
#define __FILE_UNCOMPRESS_WRAPPER__

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"

/**
Opens a file through the program that compresses it, chosen by its extension
(`.gz`, `.Z`, `.bz` and `.bz2`), or the output or the input of a command, for
a name `|command`. Other files are opened directly. The programs run in a
POSIX shell, with the name of the file quoted.

The open methods return a new stream, or null if it can not be opened, and
set `*isPipe` (if not null) to 1 when it is the output or the input of a
program and to 0 otherwise. The close methods close and delete the streams.
*/
class FileUncompressWrapper {
  public:
    static java::InputStream *openInputStreamCompressWrapper(const char *fileName, int *isPipe);
    static java::OutputStream *openOutputStreamCompressWrapper(const char *fileName, int *isPipe);
    static void closeInputStream(java::InputStream *stream);
    static void closeOutputStream(java::OutputStream *stream);
};

#endif
