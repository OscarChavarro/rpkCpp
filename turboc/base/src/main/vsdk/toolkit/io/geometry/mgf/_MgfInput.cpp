#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInput.h"

_MgfInput::_MgfInput(const String &inFileName, PersistenceElement *inOwnedSource, PersistenceElement *inSourceRef, int inId, _MgfInput *inPreviousRef):
    fileName(inFileName),
    ownedSource(inOwnedSource),
    sourceRef(inSourceRef),
    id(inId),
    inputLine(),
    lineNumber(0),
    keptLines(),
    firstKeptLineNumber(0),
    nextKeptLine(0),
    openArrays(0),
    previousRef(inPreviousRef)
{
}

_MgfInput::~_MgfInput() {
    if ( ownedSource != NULL ) {
        ownedSource->close();
        delete ownedSource;
    }
}

const String &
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

const String &
_MgfInput::getInputLine() const {
    return inputLine;
}

_MgfInput *
_MgfInput::getPrevious() const {
    return previousRef;
}

BOOLEAN
_MgfInput::readPhysicalLine(String *lineRef) {
    if ( nextKeptLine < keptLines.size() ) {
        *lineRef = keptLines.get(nextKeptLine++);
    } else {
        if ( sourceRef == NULL || sourceRef->readAsciiLine(lineRef) != PERSISTENCE_OK ) {
            return FALSE;
        }
        if ( openArrays > 0 ) {
            keptLines.add(*lineRef);
            nextKeptLine = (int)(keptLines.size());
        }
    }
    lineNumber++;
    return TRUE;
}

/**
Reads the next line, of any length. A physical line that ends with '\\'
continues on the next one. The end of a line is LF or CRLF: the source drops
the CR, so a '\\' before CRLF continues the line too
*/
BOOLEAN
_MgfInput::readNextLine() {
    String physicalLine;
    if ( !readPhysicalLine(&physicalLine) ) {
        inputLine = "";
        return FALSE;
    }
    String line = physicalLine;
    while ( physicalLine.length() > 0 && physicalLine.charAt(physicalLine.length() - 1) == '\\' ) {
        if ( !readPhysicalLine(&physicalLine) ) {
            break;
        }
        line = line + "\n" + physicalLine;
    }
    inputLine = line;
    return TRUE;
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
