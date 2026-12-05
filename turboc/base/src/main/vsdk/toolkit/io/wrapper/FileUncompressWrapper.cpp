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
static const char *const COMPRESSORS[][3] = {
    {".gz", "gunzip", "gzip"},
    {".Z", "uncompress", "compress"},
    {".bz", "bunzip", "bzip"},
    {".bz2", "bunzip2", "bzip2"}
};
static const int NUMBER_OF_COMPRESSORS = 4;

static void
setPipeFlag(int *isPipe, BOOLEAN pipe) {
    if ( isPipe != NULL ) {
        if ( pipe ) {
            *isPipe = 1;
        } else {
            *isPipe = 0;
        }
    }
}

static void
reportOpenFailure(const char *fileName, const char *action) {
    // C++ port note: String::format of the cpp port, through snprintf (the
    // same formatting)
    const int messageLength = ((int)(strlen(fileName))) + 40;
    char *message = new char[messageLength];
    snprintf(message, messageLength, "Can't open file '%s' for %s", fileName, action);
    Logger::reportMessage("FileUncompressWrapper", Logger::ERROR, "", String(message));
    delete[] message;
}

static BOOLEAN
isInvalidFileName(const char *fileName) {
    return (fileName == NULL || fileName[0] == '\0' ||
        fileName[strlen(fileName) - 1] == '/') ? TRUE : FALSE;
}

static BOOLEAN
endsWith(const char *text, const char *suffix) {
    const size_t textLength = strlen(text);
    const size_t suffixLength = strlen(suffix);
    return (suffixLength <= textLength &&
        strcmp(text + textLength - suffixLength, suffix) == 0) ? TRUE : FALSE;
}

// The text as one word of a POSIX shell, between single quotes
static void
appendShellQuoted(StringBuilder &command, const char *text) {
    command.append('\'');
    const char *c;
    for ( c = text; *c != '\0'; c++ ) {
        if ( *c == '\'' ) {
            command.append("'\\''");
        } else {
            command.append(*c);
        }
    }
    command.append('\'');
}

// The shell command that reads or writes the file, if it is not opened
// directly
static BOOLEAN
pipeCommand(const char *fileName, StreamOpenMode openMode, String &command) {
    if ( fileName[0] == '|' ) {
        command = String(fileName + 1);
        return TRUE;
    }
    int i;
    for ( i = 0; i < NUMBER_OF_COMPRESSORS; i++ ) {
        if ( endsWith(fileName, COMPRESSORS[i][0]) ) {
            StringBuilder text;
            if ( openMode == StreamOpenMode::READ ) {
                text.append(COMPRESSORS[i][1]);
                text.append(" < ");
            } else {
                text.append(COMPRESSORS[i][2]);
                text.append(" > ");
            }
            appendShellQuoted(text, fileName);
            command = text.toString();
            return TRUE;
        }
    }
    return FALSE;
}

static InputStream *
openPipeInputStream(const String &command) {
    PipeInputStream *pipeStream = new PipeInputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return NULL;
    }
    return pipeStream;
}

static OutputStream *
openPipeOutputStream(const String &command) {
    PipeOutputStream *pipeStream = new PipeOutputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return NULL;
    }
    return pipeStream;
}

InputStream *
FileUncompressWrapper::openInputStreamCompressWrapper(const char *fileName, int *isPipe) {
    setPipeFlag(isPipe, FALSE);
    if ( isInvalidFileName(fileName) ) {
        return NULL;
    }

    String command;
    const BOOLEAN pipe = pipeCommand(fileName, StreamOpenMode::READ, command);
    InputStream *stream = NULL;
    if ( pipe ) {
        stream = openPipeInputStream(command);
    } else {
        File file(fileName);
        if ( file.isFile() && file.canRead() ) {
            stream = new FileInputStream(fileName);
        }
    }

    if ( stream == NULL ) {
        reportOpenFailure(fileName, "reading");
        return NULL;
    }
    setPipeFlag(isPipe, pipe);
    return stream;
}

OutputStream *
FileUncompressWrapper::openOutputStreamCompressWrapper(const char *fileName, int *isPipe) {
    setPipeFlag(isPipe, FALSE);
    if ( isInvalidFileName(fileName) ) {
        return NULL;
    }

    String command;
    const BOOLEAN pipe = pipeCommand(fileName, StreamOpenMode::WRITE, command);
    OutputStream *stream = NULL;
    if ( pipe ) {
        stream = openPipeOutputStream(command);
    } else if ( !File(fileName).isDirectory() ) {
        FileOutputStream *file = new FileOutputStream(fileName);
        if ( file->getFD().valid() ) {
            stream = file;
        } else {
            delete file;
        }
    }

    if ( stream == NULL ) {
        reportOpenFailure(fileName, "writing");
        return NULL;
    }
    setPipeFlag(isPipe, pipe);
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
