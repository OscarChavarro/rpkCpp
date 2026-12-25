#include <stdio.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"
BOOLEAN Logger::withSystemExit = TRUE;
BOOLEAN Logger::withFatalExceptions = TRUE;
LogFile *Logger::outputRef = NULL;

void Logger::setWithSystemExit(BOOLEAN flag) { withSystemExit = flag; }
BOOLEAN Logger::isWithSystemExit() { return withSystemExit; }
void Logger::setWithFatalExceptions(BOOLEAN flag) { withFatalExceptions = flag; }
void Logger::setOutput(LogFile *logRef) { outputRef = logRef; }
LogFile *Logger::getOutput() { return outputRef; }

void Logger::forgetOutput(const LogFile *logRef)
{
    if ( outputRef == logRef ) {
        outputRef = NULL;
    }
}

void Logger::println(const String& line)
{
    if ( outputRef != NULL && outputRef->isOpen() ) {
        outputRef->write(line + "\n");
    } else {
        fprintf(stderr, "%s\n", line.c_str());
    }
}

void Logger::processFatalError(const String& method, const String& message, const Throwable* causeRef)
{
    if ( withSystemExit ) {
        exit(1);
    }
    if ( !withFatalExceptions ) {
        return;
    }
    // Turbo C++ 3.0 does not take String temporaries in conditional
    // expressions
    String m("VSDK fatal error");
    if ( !method.isEmpty() ) {
        m += " at " + method;
    }
    if ( !message.isEmpty() ) {
        m += ": " + message;
    }
    if ( causeRef != NULL ) {
        m += " | cause: ";
        m += causeRef->getMessage().c_str();
    }
    throw VSDKFatalException(m);
}

void Logger::reportMessage(const String& /*className*/, int level, const String& method, const String& message)
{
    println(message);
    if ( level == FATAL_ERROR ) {
        processFatalError(method, message, NULL);
    }
}

void Logger::reportMessageWithException(const String& /*className*/, int level, const String& method, const String& message, const Throwable* causeRef)
{
    if ( causeRef != NULL ) {
        // Turbo C++ 3.0 does not take String temporaries in conditional
        // expressions
        String line(message);
        line += " | exception: ";
        line += causeRef->getMessage().c_str();
        println(line);
    } else {
        println(message);
    }
    if ( level == FATAL_ERROR ) {
        processFatalError(method, message, causeRef);
    }
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
