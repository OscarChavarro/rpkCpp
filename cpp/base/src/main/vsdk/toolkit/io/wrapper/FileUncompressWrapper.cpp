#include <cstring>

#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/wrapper/FileUncompressWrapper.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"
#include "vsdk/toolkit/io/wrapper/StreamOpenMode.h"

namespace {

// Extension, program that reads and program that writes
const char *const COMPRESSORS[][3] = {
    {".gz", "gunzip", "gzip"},
    {".Z", "uncompress", "compress"},
    {".bz", "bunzip", "bzip"},
    {".bz2", "bunzip2", "bzip2"}
};
const int NUMBER_OF_COMPRESSORS = 4;

void
setPipeFlag(int *isPipe, bool pipe) {
    if ( isPipe != nullptr ) {
        *isPipe = pipe ? 1 : 0;
    }
}

void
reportOpenFailure(const char *fileName, const char *action) {
    Logger::reportMessage("FileUncompressWrapper", Logger::ERROR, "",
        java::String::format("Can't open file '%s' for %s", fileName, action));
}

bool
isInvalidFileName(const char *fileName) {
    return fileName == nullptr || fileName[0] == '\0' ||
        fileName[std::strlen(fileName) - 1] == '/';
}

bool
endsWith(const char *text, const char *suffix) {
    const size_t textLength = std::strlen(text);
    const size_t suffixLength = std::strlen(suffix);
    return suffixLength <= textLength &&
        std::strcmp(text + textLength - suffixLength, suffix) == 0;
}

// The text as one word of a POSIX shell, between single quotes
void
appendShellQuoted(java::StringBuilder &command, const char *text) {
    command.append('\'');
    for ( const char *c = text; *c != '\0'; c++ ) {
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
bool
pipeCommand(const char *fileName, StreamOpenMode openMode, java::String &command) {
    if ( fileName[0] == '|' ) {
        command = java::String(fileName + 1);
        return true;
    }
    for ( int i = 0; i < NUMBER_OF_COMPRESSORS; i++ ) {
        if ( endsWith(fileName, COMPRESSORS[i][0]) ) {
            java::StringBuilder text;
            if ( openMode == StreamOpenMode::READ ) {
                text.append(COMPRESSORS[i][1]);
                text.append(" < ");
            } else {
                text.append(COMPRESSORS[i][2]);
                text.append(" > ");
            }
            appendShellQuoted(text, fileName);
            command = text.toString();
            return true;
        }
    }
    return false;
}

java::InputStream *
openPipeInputStream(const java::String &command) {
    PipeInputStream *pipeStream = new PipeInputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return nullptr;
    }
    return pipeStream;
}

java::OutputStream *
openPipeOutputStream(const java::String &command) {
    PipeOutputStream *pipeStream = new PipeOutputStream(command.c_str());
    if ( !pipeStream->isOpen() ) {
        delete pipeStream;
        return nullptr;
    }
    return pipeStream;
}

} // namespace

java::InputStream *
FileUncompressWrapper::openInputStreamCompressWrapper(const char *fileName, int *isPipe) {
    setPipeFlag(isPipe, false);
    if ( isInvalidFileName(fileName) ) {
        return nullptr;
    }

    java::String command;
    const bool pipe = pipeCommand(fileName, StreamOpenMode::READ, command);
    java::InputStream *stream = nullptr;
    if ( pipe ) {
        stream = openPipeInputStream(command);
    } else {
        java::File file(fileName);
        if ( file.isFile() && file.canRead() ) {
            stream = new java::FileInputStream(fileName);
        }
    }

    if ( stream == nullptr ) {
        reportOpenFailure(fileName, "reading");
        return nullptr;
    }
    setPipeFlag(isPipe, pipe);
    return stream;
}

java::OutputStream *
FileUncompressWrapper::openOutputStreamCompressWrapper(const char *fileName, int *isPipe) {
    setPipeFlag(isPipe, false);
    if ( isInvalidFileName(fileName) ) {
        return nullptr;
    }

    java::String command;
    const bool pipe = pipeCommand(fileName, StreamOpenMode::WRITE, command);
    java::OutputStream *stream = nullptr;
    if ( pipe ) {
        stream = openPipeOutputStream(command);
    } else if ( !java::File(fileName).isDirectory() ) {
        java::FileOutputStream *file = new java::FileOutputStream(fileName);
        if ( file->getFD().valid() ) {
            stream = file;
        } else {
            delete file;
        }
    }

    if ( stream == nullptr ) {
        reportOpenFailure(fileName, "writing");
        return nullptr;
    }
    setPipeFlag(isPipe, pipe);
    return stream;
}

void
FileUncompressWrapper::closeInputStream(java::InputStream *stream) {
    if ( stream == nullptr ) {
        return;
    }
    stream->close();
    delete stream;
}

void
FileUncompressWrapper::closeOutputStream(java::OutputStream *stream) {
    if ( stream == nullptr ) {
        return;
    }
    stream->close();
    delete stream;
}
