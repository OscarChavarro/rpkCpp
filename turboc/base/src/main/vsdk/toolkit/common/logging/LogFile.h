#ifndef __LOG_FILE__
#define __LOG_FILE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

class OutputStream;

/**
Port of Java's `vsdk.toolkit.common.logging.LogFile`: a text that a program
writes piece by piece while it runs (a trace, a debug log), in a file or in
any other output stream. A log never stops the program: when a write fails
the log closes itself and writes nothing more. Logger writes its reports into
one when it is given one with Logger::setOutput; by default they go to the
standard error.

C++ port note: the log deletes the stream that it makes for a file name, and
only closes a stream that it is given, which stays owned by the caller.
Without exceptions (Turbo C++ 3.0) a failed write is not seen by the log.
*/
class LogFile {
  private:
    OutputStream *stream;
    /// True when the log made the stream (open with a file name) and deletes it
    BOOLEAN ownsStream;

    LogFile(const LogFile &);
    LogFile &operator=(const LogFile &);

  public:
    LogFile();
    ~LogFile();

    /**
    Creates (or truncates) the file, closing what the log had open before.
    @return FALSE when the file can not be created
    */
    BOOLEAN open(const String &fileName);

    /**
    Writes into the stream from now on, closing what the log had open before;
    the log closes the stream when it is closed.
    @return FALSE for a NULL stream
    */
    BOOLEAN open(OutputStream *outputStream);

    BOOLEAN isOpen() const;

    /**
    Appends the text, in UTF-8 (nothing when the log is not open).
    */
    void write(const String &text);

    void close();
};

#endif
