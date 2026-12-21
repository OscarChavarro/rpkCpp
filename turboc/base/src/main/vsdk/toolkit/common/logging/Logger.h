#ifndef __LOGGER__
#define __LOGGER__


#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/lang/Throwable.h"
class LogFile;
class Logger {
public:
    enum {
        WARNING = 1,
        ERROR = 2,
        FATAL_ERROR = 3,
        DEBUG = 4,
        VERBOSE = 5
    };

    static void setWithSystemExit(BOOLEAN flag);
    static BOOLEAN isWithSystemExit();
    static void setWithFatalExceptions(BOOLEAN flag);

    /**
    Where the reports go from now on: an open log, or NULL (the default) for
    the standard error. While the log is closed they go to the standard error
    too. The log stays owned by the caller.
    */
    static void setOutput(LogFile *log);
    static LogFile *getOutput();

    static void reportMessage(const String& className, int level, const String& method, const String& message);
    static void reportMessageWithException(const String& className, int level, const String& method, const String& message, const Throwable* cause);

private:
    static BOOLEAN withSystemExit;
    static BOOLEAN withFatalExceptions;
    static LogFile *output;
    static void println(const String& line);
    static void processFatalError(const String& method, const String& message, const Throwable* cause);
};


#endif
