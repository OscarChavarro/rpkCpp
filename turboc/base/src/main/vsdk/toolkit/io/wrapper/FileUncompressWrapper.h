#ifndef __FILE_UNCOMPRESS_WRAPPER__
#define __FILE_UNCOMPRESS_WRAPPER__

#include "vsdk/toolkit/common/VSDK.h"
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
    /// BORROW: `fileNameRef`, `isPipeRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static InputStream *openInputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef);
    /// BORROW: `fileNameRef`, `isPipeRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static OutputStream *openOutputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef);
    /// OWN: `stream`: deleted by the callee.
    static void closeInputStream(InputStream *stream);
    /// OWN: `stream`: deleted by the callee.
    static void closeOutputStream(OutputStream *stream);
};

#endif
