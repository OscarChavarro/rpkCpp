#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInput.h"

_MgfInput::_MgfInput(const java::String &inFileName, PersistenceElement *inSource, bool inOwnsSource, int inId, _MgfInput *inPrevious):
    fileName(inFileName),
    source(inSource),
    ownsSource(inOwnsSource),
    id(inId),
    inputLine(),
    lineNumber(0),
    keptLines(),
    firstKeptLineNumber(0),
    nextKeptLine(0),
    openArrays(0),
    previous(inPrevious)
{
}

_MgfInput::~_MgfInput() {
    if ( ownsSource && source != nullptr ) {
        source->close();
        delete source;
    }
}

const java::String &
_MgfInput::getFileName() const {
    return fileName;
}

int
_MgfInput::getId() const {
    return id;
}

int
_MgfInput::getLineNumber() const {
    return lineNumber;
}

const java::String &
_MgfInput::getInputLine() const {
    return inputLine;
}

_MgfInput *
_MgfInput::getPrevious() const {
    return previous;
}

bool
_MgfInput::readPhysicalLine(java::String *line) {
    if ( nextKeptLine < keptLines.size() ) {
        *line = keptLines.get(nextKeptLine++);
    } else {
        if ( source == nullptr || source->readAsciiLine(line) != PERSISTENCE_OK ) {
            return false;
        }
        if ( openArrays > 0 ) {
            keptLines.add(*line);
            nextKeptLine = static_cast<int>(keptLines.size());
        }
    }
    lineNumber++;
    return true;
}

/**
Reads the next line, of any length. A physical line that ends with '\\'
continues on the next one. The end of a line is LF or CRLF: the source drops
the CR, so a '\\' before CRLF continues the line too
*/
bool
_MgfInput::readNextLine() {
    java::String physicalLine;
    if ( !readPhysicalLine(&physicalLine) ) {
        inputLine = "";
        return false;
    }
    java::String line = physicalLine;
    while ( physicalLine.length() > 0 && physicalLine.charAt(physicalLine.length() - 1) == '\\' ) {
        if ( !readPhysicalLine(&physicalLine) ) {
            break;
        }
        line = line + "\n" + physicalLine;
    }
    inputLine = line;
    return true;
}

void
_MgfInput::beginArray() {
    if ( openArrays == 0 && nextKeptLine == keptLines.size() ) {
        keptLines.clear();
        nextKeptLine = 0;
        firstKeptLineNumber = lineNumber;
    }
    openArrays++;
}

int
_MgfInput::rewindTo(int inLineNumber) {
    const int index = inLineNumber - firstKeptLineNumber;
    if ( openArrays <= 0 || index < 0 || index > keptLines.size() ) {
        return MgfError::MGF_ERROR_FILE_SEEK_ERROR;
    }
    nextKeptLine = index;
    lineNumber = inLineNumber;
    return MgfError::MGF_OK;
}

void
_MgfInput::endArray() {
    if ( openArrays > 0 ) {
        openArrays--;
    }
    if ( openArrays == 0 && nextKeptLine == keptLines.size() ) {
        keptLines.clear();
        nextKeptLine = 0;
    }
}
