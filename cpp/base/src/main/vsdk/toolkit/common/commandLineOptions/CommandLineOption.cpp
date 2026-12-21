#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

CommandLineOption::CommandLineOption(const char *name, int valueCount, const char *valueNames, const char *description):
    name(name),
    shortName('\0'),
    valueCount(valueCount),
    minimumValueCount(valueCount),
    impliedValue(""),
    valueNames(valueNames == nullptr ? "" : valueNames),
    description(description == nullptr ? "" : description),
    given(false),
    present(false),
    toolkitNative(false),
    passedToToolkit(false),
    required(false)
{
}

CommandLineOption::~CommandLineOption() {
}

const java::String &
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

bool
CommandLineOption::isOpenEnded() const {
    return false;
}

const java::String &
CommandLineOption::getValueNames() const {
    return valueNames;
}

const java::String &
CommandLineOption::getDescription() const {
    return description;
}

java::String
CommandLineOption::getSpelling() const {
    if ( toolkitNative ) {
        return java::String("-") + name;
    }
    return java::String("--") + name;
}

bool
CommandLineOption::isToolkitNative() const {
    return toolkitNative;
}

void
CommandLineOption::setToolkitNative(bool passToToolkit) {
    toolkitNative = true;
    passedToToolkit = passToToolkit;
}

void
CommandLineOption::setRequired() {
    required = true;
}

bool
CommandLineOption::isRequired() const {
    return required;
}

bool
CommandLineOption::isPassedToToolkit() const {
    return passedToToolkit;
}

void
CommandLineOption::setPassedToToolkit(bool passToToolkit) {
    passedToToolkit = passToToolkit;
}

bool
CommandLineOption::isGiven() const {
    return given;
}

bool
CommandLineOption::isPresent() const {
    return present;
}

bool
CommandLineOption::parse(const java::String *values, int count, CommandLineDiagnostics &diagnostics) {
    present = true;
    if ( count < minimumValueCount || count > valueCount ) {
        reportValueError(diagnostics, java::String::format("needs %d value%s (%s)",
            valueCount, valueCount == 1 ? "" : "s", valueNames.c_str()));
        return false;
    }
    bool valid;
    if ( count == valueCount ) {
        valid = parseValues(values, diagnostics);
    } else {
        java::String *complete = new java::String[valueCount];
        for ( int i = 0; i < valueCount; i++ ) {
            complete[i] = i < count ? values[i] : impliedValue;
        }
        valid = parseValues(complete, diagnostics);
        delete[] complete;
    }
    if ( !valid ) {
        return false;
    }
    given = true;
    return true;
}

bool
CommandLineOption::isNegatable() const {
    return false;
}

void
CommandLineOption::negate() {
}

bool
CommandLineOption::hasValue() const {
    return true;
}

int
CommandLineOption::getOccurrenceCount() const {
    return 1;
}

void
CommandLineOption::appendOccurrence(int /*index*/, java::StringBuilder &out) const {
    appendCurrentValue(out);
}

void
CommandLineOption::appendHelpDetails(java::StringBuilder & /*out*/, const java::String & /*indent*/, bool /*markdown*/) const {
}

java::String
CommandLineOption::checkDeclaration() const {
    return java::String("");
}

void
CommandLineOption::reportValueError(CommandLineDiagnostics &diagnostics, const java::String &problem) const {
    diagnostics.addError(java::String("option '") + getSpelling() + "': " + problem);
}

void
CommandLineOption::markGiven() {
    given = true;
    present = true;
}
