#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/LogFile.h"

LogFile::LogFile():
    stream(nullptr),
    ownsStream(false)
{
}

LogFile::~LogFile()
{
    close();
}

bool LogFile::open(const java::String &fileName)
{
    close();
    java::FileOutputStream *file = new java::FileOutputStream(fileName.c_str());
    if ( !file->getFD().valid() ) {
        delete file;
        return false;
    }
    stream = file;
    ownsStream = true;
    return true;
}

bool LogFile::open(java::OutputStream *outputStream)
{
    close();
    stream = outputStream;
    ownsStream = false;
    return stream != nullptr;
}

bool LogFile::isOpen() const
{
    return stream != nullptr;
}

void LogFile::write(const java::String &text)
{
    if ( stream == nullptr || text.length() == 0 ) {
        return;
    }
    try {
        stream->write(reinterpret_cast<const unsigned char *>(text.c_str()), 0, text.length());
        stream->flush();
    }
    catch ( const java::IOException & ) {
        close();
    }
}

void LogFile::close()
{
    if ( stream == nullptr ) {
        return;
    }
    java::OutputStream *closing = stream;
    const bool deleting = ownsStream;
    stream = nullptr;
    ownsStream = false;
    try {
        closing->close();
    }
    catch ( const java::IOException & ) {
        // The log is closed anyway: nothing more is written to it
    }
    if ( deleting ) {
        delete closing;
    }
}
