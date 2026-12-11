#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineDiagnostics.h"

CommandLineDiagnostics::CommandLineDiagnostics(): messages(), severities(), errorCount(0) {
}

void
CommandLineDiagnostics::addError(const java::String &message) {
    messages.add(message);
    severities.add(ERROR_MESSAGE);
    errorCount++;
}

void
CommandLineDiagnostics::addWarning(const java::String &message) {
    messages.add(message);
    severities.add(WARNING_MESSAGE);
}

int
CommandLineDiagnostics::size() const {
    return static_cast<int>(messages.size());
}

const java::String &
CommandLineDiagnostics::getMessage(int index) const {
    return messages.get(index);
}

bool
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

bool
CommandLineDiagnostics::hasErrors() const {
    return errorCount > 0;
}
