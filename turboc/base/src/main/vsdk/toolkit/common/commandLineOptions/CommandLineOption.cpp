#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

CommandLineOption::CommandLineOption(const char *name, int valueCount, const char *valueNames, const char *description):
    name(name),
    shortName('\0'),
    valueCount(valueCount),
    minimumValueCount(valueCount),
    impliedValue(""),
    valueNames(valueNames == NULL ? "" : valueNames),
    description(description == NULL ? "" : description),
    given(FALSE),
    present(FALSE),
    toolkitNative(FALSE),
    passedToToolkit(FALSE),
    required(FALSE)
{
}

CommandLineOption::~CommandLineOption() {
}

const String &
CommandLineOption::getName() const {
    return name;
}

char
CommandLineOption::getShortName() const {
    return shortName;
}

void
CommandLineOption::setShortName(char letter) {
    shortName = letter;
}

int
CommandLineOption::getValueCount() const {
    return valueCount;
}

int
CommandLineOption::getMinimumValueCount() const {
    return minimumValueCount;
}

void
CommandLineOption::setOptionalValues(int minimumCount, const char *implied) {
    minimumValueCount = minimumCount;
    impliedValue = implied;
}

BOOLEAN
CommandLineOption::isOpenEnded() const {
    return FALSE;
}

const String &
CommandLineOption::getValueNames() const {
    return valueNames;
}

const String &
CommandLineOption::getDescription() const {
    return description;
}

String
CommandLineOption::getSpelling() const {
    if ( toolkitNative ) {
        return String("-") + name;
    }
    return String("--") + name;
}

BOOLEAN
CommandLineOption::isToolkitNative() const {
    return toolkitNative;
}

void
CommandLineOption::setToolkitNative(BOOLEAN passToToolkit) {
    toolkitNative = TRUE;
    passedToToolkit = passToToolkit;
}

void
CommandLineOption::setRequired() {
    required = TRUE;
}

BOOLEAN
CommandLineOption::isRequired() const {
    return required;
}

BOOLEAN
CommandLineOption::isPassedToToolkit() const {
    return passedToToolkit;
}

void
CommandLineOption::setPassedToToolkit(BOOLEAN passToToolkit) {
    passedToToolkit = passToToolkit;
}

BOOLEAN
CommandLineOption::isGiven() const {
    return given;
}

BOOLEAN
CommandLineOption::isPresent() const {
    return present;
}

BOOLEAN
CommandLineOption::parse(const String *values, int count, CommandLineDiagnostics &diagnostics) {
    present = TRUE;
    if ( count < minimumValueCount || count > valueCount ) {
        // No String::format in this port: the message is concatenated
        String problem = String("needs ") + String::valueOf(valueCount) + " value";
        if ( valueCount != 1 ) {
            problem += "s";
        }
        reportValueError(diagnostics, problem + " (" + valueNames + ")");
        return FALSE;
    }
    BOOLEAN valid;
    if ( count == valueCount ) {
        valid = parseValues(values, diagnostics);
    } else {
        String *complete = new String[valueCount];
        for ( int i = 0; i < valueCount; i++ ) {
            complete[i] = i < count ? values[i] : impliedValue;
        }
        valid = parseValues(complete, diagnostics);
        delete[] complete;
    }
    if ( !valid ) {
        return FALSE;
    }
    given = TRUE;
    return TRUE;
}

BOOLEAN
CommandLineOption::isNegatable() const {
    return FALSE;
}

void
CommandLineOption::negate() {
}

BOOLEAN
CommandLineOption::hasValue() const {
    return TRUE;
}

int
CommandLineOption::getOccurrenceCount() const {
    return 1;
}

void
CommandLineOption::appendOccurrence(int /*index*/, StringBuilder &out) const {
    appendCurrentValue(out);
}

void
CommandLineOption::appendHelpDetails(StringBuilder & /*out*/, const String & /*indent*/, BOOLEAN /*markdown*/) const {
}

String
CommandLineOption::checkDeclaration() const {
    return String("");
}

void
CommandLineOption::reportValueError(CommandLineDiagnostics &diagnostics, const String &problem) const {
    diagnostics.addError(String("option '") + getSpelling() + "': " + problem);
}

void
CommandLineOption::markGiven() {
    given = TRUE;
    present = TRUE;
}
