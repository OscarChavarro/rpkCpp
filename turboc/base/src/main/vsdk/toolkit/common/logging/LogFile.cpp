#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"

LogFile::LogFile():
    stream(NULL),
    ownsStream(FALSE)
{
}

LogFile::~LogFile()
{
    close();
}

BOOLEAN
LogFile::open(const String &fileName)
{
    close();
    FileOutputStream *file = new FileOutputStream(fileName.c_str());
    if ( !file->getFD().valid() ) {
        delete file;
        return FALSE;
    }
    stream = file;
    ownsStream = TRUE;
    return TRUE;
}

BOOLEAN
LogFile::open(OutputStream *outputStream)
{
    close();
    stream = outputStream;
    ownsStream = FALSE;
    return stream != NULL;
}

BOOLEAN
LogFile::isOpen() const
{
    return stream != NULL;
}

void
LogFile::write(const String &text)
{
    if ( stream == NULL || text.length() == 0 ) {
        return;
    }
    try {
        stream->write((const unsigned char *)text.c_str(), 0, text.length());
        stream->flush();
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
    if ( stream == NULL ) {
        return;
    }
    OutputStream *closing = stream;
    BOOLEAN deleting = ownsStream;
    stream = NULL;
    ownsStream = FALSE;
    try {
        closing->close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        // The log is closed anyway: nothing more is written to it
    }
#endif
    if ( deleting ) {
        delete closing;
    }
}
