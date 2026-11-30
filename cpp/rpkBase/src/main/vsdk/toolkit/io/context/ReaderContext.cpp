#include "vsdk/toolkit/io/context/ReaderContext.h"

ReaderContext::ReaderContext():
    fileName(),
    inputStream(nullptr),
    fileContextId(0),
    inputLine(),
    lineNumber(0),
    isPipe(0),
    prev(nullptr)
{
}
