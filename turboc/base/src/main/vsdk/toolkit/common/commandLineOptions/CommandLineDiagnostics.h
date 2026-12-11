#ifndef __COMMAND_LINE_DIAGNOSTICS__
#define __COMMAND_LINE_DIAGNOSTICS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
The messages of a command line parse: errors (the program must not run) and
warnings (the program runs, the message tells the user that part of the
command line has no effect). Messages keep the order in which they were
found.
*/
class CommandLineDiagnostics {
  public:
    enum Severity {
        ERROR_MESSAGE = 0,
        WARNING_MESSAGE = 1
    };

  private:
    ArrayList<String> messages;
    ArrayList<int> severities;
    int errorCount;

  public:
    CommandLineDiagnostics();

    void addError(const String &message);
    void addWarning(const String &message);

    int size() const;
    const String &getMessage(int index) const;
    BOOLEAN isError(int index) const;
    int getErrorCount() const;
    int getWarningCount() const;
    BOOLEAN hasErrors() const;
};

#endif
