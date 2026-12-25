#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"

LogFile::LogFile():
    ownedStream(NULL),
    streamRef(NULL)
{
}

LogFile::~LogFile()
{
    Logger::forgetOutput(this);
    close();
}

BOOLEAN
LogFile::open(const String &fileName)
{
    close();
    /// OWN: deleted in this function, handed to `ownedStream`.
    FileOutputStream *file = new FileOutputStream(fileName.c_str());
    if ( !file->getFD().valid() ) {
        delete file;
        return FALSE;
    }
    ownedStream = file;
    streamRef = file;
    return TRUE;
}

BOOLEAN
LogFile::open(OutputStream *outputStreamRef)
{
    close();
    streamRef = outputStreamRef;
    return streamRef != NULL;
}

BOOLEAN
LogFile::isOpen() const
{
    return streamRef != NULL;
}

void
LogFile::write(const String &text)
{
    if ( streamRef == NULL || text.length() == 0 ) {
        return;
    }
    try {
        streamRef->write((const unsigned char *)text.c_str(), 0, text.length());
        streamRef->flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        close();
    }
#endif
}

void
LogFile::close()
{
    if ( streamRef == NULL ) {
        return;
    }
    /// BORROW: the stream that this log leaves; valid in this function; never deleted through this
    /// pointer.
    OutputStream *closingRef = streamRef;
    /// OWN: the same stream when this log made it, else null; deleted in this function.
    OutputStream *closingOwned = ownedStream;
    streamRef = NULL;
    ownedStream = NULL;
    try {
        closingRef->close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        // The log is closed anyway: nothing more is written to it
    }
#endif
    delete closingOwned;
}
