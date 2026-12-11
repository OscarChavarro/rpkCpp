#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineDiagnostics.h"

CommandLineDiagnostics::CommandLineDiagnostics(): messages(), severities(), errorCount(0) {
}

void
CommandLineDiagnostics::addError(const String &message) {
    messages.add(message);
    severities.add(ERROR_MESSAGE);
    errorCount++;
}

void
CommandLineDiagnostics::addWarning(const String &message) {
    messages.add(message);
    severities.add(WARNING_MESSAGE);
}

int
CommandLineDiagnostics::size() const {
    return (int)(messages.size());
}

const String &
CommandLineDiagnostics::getMessage(int index) const {
    return messages.get(index);
}

BOOLEAN
CommandLineDiagnostics::isError(int index) const {
    return severities.get(index) == ERROR_MESSAGE;
}

int
CommandLineDiagnostics::getErrorCount() const {
    return errorCount;
}

int
CommandLineDiagnostics::getWarningCount() const {
    return size() - errorCount;
}

BOOLEAN
CommandLineDiagnostics::hasErrors() const {
    return errorCount > 0;
}
