#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"
#include "vsdk/toolkit/io/wrapper/StreamOpenMode.h"

// Extension, program that reads and program that writes
/// BORROW: string constants; never deleted.
static const char *const COMPRESSORS[][3] = {
    {".gz", "gunzip", "gzip"},
    {".Z", "uncompress", "compress"},
    {".bz", "bunzip", "bzip"},
    {".bz2", "bunzip2", "bzip2"}
};
static const int NUMBER_OF_COMPRESSORS = 4;

/// BORROW: `isPipeRef`: valid during the call; never deleted here.
static void
setPipeFlag(int *isPipeRef, BOOLEAN pipe) {
    if ( isPipeRef != NULL ) {
        if ( pipe ) {
            *isPipeRef = 1;
        } else {
            *isPipeRef = 0;
        }
    }
}

/// BORROW: `fileNameRef`, `actionRef`: valid during the call; never deleted here.
static void
reportOpenFailure(const char *fileNameRef, const char *actionRef) {
    // C++ port note: String::format of the cpp port, through snprintf (the
    // same formatting)
    const int messageLength = ((int)(strlen(fileNameRef))) + 40;
    /// OWN: deleted in this function.
    char *message = new char[messageLength];
    snprintf(message, messageLength, "Can't open file '%s' for %s", fileNameRef, actionRef);
    Logger::reportMessage("FileUncompressWrapper", Logger::ERROR, "", String(message));
    delete[] message;
}

/// BORROW: `fileNameRef`: valid during the call; never deleted here.
static BOOLEAN
isInvalidFileName(const char *fileNameRef) {
    return (fileNameRef == NULL || fileNameRef[0] == '\0' ||
        fileNameRef[strlen(fileNameRef) - 1] == '/') ? TRUE : FALSE;
}

/// BORROW: `textRef`, `suffixRef`: valid during the call; never deleted here.
static BOOLEAN
endsWith(const char *textRef, const char *suffixRef) {
    const size_t textLength = strlen(textRef);
    const size_t suffixLength = strlen(suffixRef);
    return (suffixLength <= textLength &&
        strcmp(textRef + textLength - suffixLength, suffixRef) == 0) ? TRUE : FALSE;
}

// The text as one word of a POSIX shell, between single quotes
/// BORROW: `textRef`: valid during the call; never deleted here.
static void
appendShellQuoted(StringBuilder &command, const char *textRef) {
    command.append('\'');
    /// BORROW: parameter `textRef`; valid in this function; never deleted here.
    const char *cRef;
    for ( cRef = textRef; *cRef != '\0'; cRef++ ) {
        if ( *cRef == '\'' ) {
            command.append("'\\''");
        } else {
            command.append(*cRef);
        }
    }
    command.append('\'');
}

// The shell command that reads or writes the file, if it is not opened
// directly
/// BORROW: `fileNameRef`: valid during the call; never deleted here.
static BOOLEAN
pipeCommand(const char *fileNameRef, StreamOpenMode openMode, String &command) {
    if ( fileNameRef[0] == '|' ) {
        command = String(fileNameRef + 1);
        return TRUE;
    }
    int i;
    for ( i = 0; i < NUMBER_OF_COMPRESSORS; i++ ) {
        if ( endsWith(fileNameRef, COMPRESSORS[i][0]) ) {
            StringBuilder text;
            if ( openMode == StreamOpenMode::READ ) {
                text.append(COMPRESSORS[i][1]);
                text.append(" < ");
            } else {
                text.append(COMPRESSORS[i][2]);
                text.append(" > ");
            }
            appendShellQuoted(text, fileNameRef);
            command = text.toString();
            return TRUE;
        }
    }
    return FALSE;
}

/// OWN (return): new object; the caller deletes it.
static InputStream *
openPipeInputStream(const String &command) {
    /// OWN: deleted in this function, returned to the caller.
    PipeInputStream *pipeStream = new PipeInputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return NULL;
    }
    return pipeStream;
}

/// OWN (return): new object; the caller deletes it.
static OutputStream *
openPipeOutputStream(const String &command) {
    /// OWN: deleted in this function, returned to the caller.
    PipeOutputStream *pipeStream = new PipeOutputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return NULL;
    }
    return pipeStream;
}

InputStream *
FileUncompressWrapper::openInputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef) {
    setPipeFlag(isPipeRef, FALSE);
    if ( isInvalidFileName(fileNameRef) ) {
        return NULL;
    }

    String command;
    const BOOLEAN pipe = pipeCommand(fileNameRef, StreamOpenMode::READ, command);
    /// OWN: returned to the caller.
    InputStream *stream = NULL;
    if ( pipe ) {
        stream = openPipeInputStream(command);
    } else {
        File file(fileNameRef);
        if ( file.isFile() && file.canRead() ) {
            stream = new FileInputStream(fileNameRef);
        }
    }

    if ( stream == NULL ) {
        reportOpenFailure(fileNameRef, "reading");
        return NULL;
    }
    setPipeFlag(isPipeRef, pipe);
    return stream;
}

OutputStream *
FileUncompressWrapper::openOutputStreamCompressWrapper(const char *fileNameRef, int *isPipeRef) {
    setPipeFlag(isPipeRef, FALSE);
    if ( isInvalidFileName(fileNameRef) ) {
        return NULL;
    }

    String command;
    const BOOLEAN pipe = pipeCommand(fileNameRef, StreamOpenMode::WRITE, command);
    /// OWN: returned to the caller.
    OutputStream *stream = NULL;
    if ( pipe ) {
        stream = openPipeOutputStream(command);
    } else if ( !File(fileNameRef).isDirectory() ) {
        /// OWN: deleted in this function, returned to the caller.
        FileOutputStream *file = new FileOutputStream(fileNameRef);
        if ( file->getFD().valid() ) {
            stream = file;
        } else {
            delete file;
        }
    }

    if ( stream == NULL ) {
        reportOpenFailure(fileNameRef, "writing");
        return NULL;
    }
    setPipeFlag(isPipeRef, pipe);
    return stream;
}

void
FileUncompressWrapper::closeInputStream(InputStream *stream) {
    if ( stream == NULL ) {
        return;
    }
    stream->close();
    delete stream;
}

void
FileUncompressWrapper::closeOutputStream(OutputStream *stream) {
    if ( stream == NULL ) {
        return;
    }
    stream->close();
    delete stream;
}
