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
    /// BORROW: `logRef`: log of the caller, or null; must live until it is replaced; never deleted
    /// here.
    static void setOutput(LogFile *logRef);
    /// BORROW (return): attribute `outputRef`; never deleted by the caller.
    static LogFile *getOutput();
    /**
    Makes the reports go to the standard error again if `logRef` is the
    current output. The destructor of LogFile calls it, so a deleted log is
    never used.
    */
    /// BORROW: `logRef`: only compared; never deleted here.
    static void forgetOutput(const LogFile *logRef);

    static void reportMessage(const String& className, int level, const String& method, const String& message);
    /// BORROW: `causeRef`: valid during the call; never deleted here.
    static void reportMessageWithException(const String& className, int level, const String& method, const String& message, const Throwable* causeRef);

private:
    static BOOLEAN withSystemExit;
    static BOOLEAN withFatalExceptions;
    /// BORROW: log of the program, or null; the destructor of the log sets it to null. Thread
    /// safety: not protected; set it before starting threads that report, and delete the log after
    /// they end.
    static LogFile *outputRef;
    static void println(const String& line);
    /// BORROW: `causeRef`: valid during the call; never deleted here.
    static void processFatalError(const String& method, const String& message, const Throwable* causeRef);
};


#endif
