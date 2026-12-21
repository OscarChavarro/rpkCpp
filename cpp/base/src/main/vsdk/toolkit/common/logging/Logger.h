#ifndef __LOGGER__
#define __LOGGER__


#include "java/lang/Exception.h"
#include "java/lang/String.h"
class LogFile;
class Logger {
public:
    static const int WARNING = 1;
    static const int ERROR = 2;
    static const int FATAL_ERROR = 3;
    static const int DEBUG = 4;
    static const int VERBOSE = 5;

    static bool isWithSystemExit();
    static void setWithSystemExit(bool flag);
    static void setWithFatalExceptions(bool flag);

    /**
    Where the reports go from now on: an open log, or nullptr (the default)
    for the standard error. While the log is closed they go to the standard
    error too. The log stays owned by the caller.
    */
    static void setOutput(LogFile *log);
    static LogFile *getOutput();

    static void reportMessage(const java::String& className, int level, const java::String& method, const java::String& message);
    static void reportMessageWithException(const java::String& className, int level, const java::String& method, const java::String& message, const java::Exception* cause);

private:
    static bool withSystemExit;
    static bool withFatalExceptions;
    static LogFile *output;
    /// C++ port note: emulates the lazy Java static initializer.
    static bool staticInitialized;
    static void staticInitialize();
    static void println(const java::String& line);
    static void processFatalError(const java::String& method, const java::String& message, const java::Exception* cause);
};


#endif
