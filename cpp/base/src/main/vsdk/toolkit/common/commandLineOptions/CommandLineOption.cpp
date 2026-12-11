#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

CommandLineOption::CommandLineOption(const char *name, int valueCount, const char *valueNames, const char *description):
    name(name),
    shortName('\0'),
    valueCount(valueCount),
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
    if ( count != valueCount ) {
        reportValueError(diagnostics, java::String::format("needs %d value%s (%s)",
            valueCount, valueCount == 1 ? "" : "s", valueNames.c_str()));
        return false;
    }
    if ( !parseValues(values, diagnostics) ) {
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
