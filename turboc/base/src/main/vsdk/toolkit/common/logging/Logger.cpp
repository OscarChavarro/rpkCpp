#include <stdio.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/LogFile.h"
#include "vsdk/toolkit/common/logging/Logger.h"
BOOLEAN Logger::withSystemExit = TRUE;
BOOLEAN Logger::withFatalExceptions = TRUE;
LogFile *Logger::output = NULL;

void Logger::setWithSystemExit(BOOLEAN flag) { withSystemExit = flag; }
BOOLEAN Logger::isWithSystemExit() { return withSystemExit; }
void Logger::setWithFatalExceptions(BOOLEAN flag) { withFatalExceptions = flag; }
void Logger::setOutput(LogFile *log) { output = log; }
LogFile *Logger::getOutput() { return output; }

void Logger::println(const String& line)
{
    if ( output != NULL && output->isOpen() ) {
        output->write(line + "\n");
    } else {
        fprintf(stderr, "%s\n", line.c_str());
    }
}

void Logger::processFatalError(const String& method, const String& message, const Throwable* cause)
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
    if ( cause != NULL ) {
        m += " | cause: ";
        m += cause->getMessage().c_str();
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

void Logger::reportMessageWithException(const String& /*className*/, int level, const String& method, const String& message, const Throwable* cause)
{
    if ( cause != NULL ) {
        // Turbo C++ 3.0 does not take String temporaries in conditional
        // expressions
        String line(message);
        line += " | exception: ";
        line += cause->getMessage().c_str();
        println(line);
    } else {
        println(message);
    }
    if ( level == FATAL_ERROR ) {
        processFatalError(method, message, cause);
    }
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
