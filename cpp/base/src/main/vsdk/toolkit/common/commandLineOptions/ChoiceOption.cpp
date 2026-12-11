#include <cstring>

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"

ChoiceOption::ChoiceOption(
    const char *name,
    const char *valueName,
    const char *description,
    const CommandLineChoice *choices,
    int choiceCount,
    int defaultValue):
    CommandLineOption(name, 1, valueName, description),
    choices(choices),
    choiceCount(choiceCount),
    defaultValue(defaultValue),
    value(defaultValue)
{
}

int
ChoiceOption::findChoice(const java::String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choices[i].name) ) {
            return i;
        }
    }
    return -1;
}

void
ChoiceOption::appendChoiceNames(java::StringBuilder &out) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( i > 0 ) {
            out.append(", ");
        }
        out.append(choices[i].name);
    }
}

bool
ChoiceOption::parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) {
    const int index = findChoice(values[0]);
    if ( index < 0 ) {
        java::StringBuilder problem;
        problem.append("'");
        problem.append(values[0]);
        problem.append("' is not one of ");
        appendChoiceNames(problem);
        reportValueError(diagnostics, problem.toString());
        return false;
    }
    value = choices[index].value;
    return true;
}

int
ChoiceOption::getValue() const {
    return value;
}

int
ChoiceOption::getDefaultValue() const {
    return defaultValue;
}

int
ChoiceOption::getChoiceCount() const {
    return choiceCount;
}

const CommandLineChoice &
ChoiceOption::getChoice(int index) const {
    return choices[index];
}

const char *
ChoiceOption::getChoiceName(int choiceValue) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( choices[i].value == choiceValue ) {
            return choices[i].name;
        }
    }
    return nullptr;
}

void
ChoiceOption::appendDefaultValue(java::StringBuilder &out) const {
    const char *name = getChoiceName(defaultValue);
    if ( name != nullptr ) {
        out.append(name);
    }
}

void
ChoiceOption::appendCurrentValue(java::StringBuilder &out) const {
    const char *name = getChoiceName(value);
    if ( name != nullptr ) {
        out.append(name);
    }
}

/**
One line per choice: its name, padded to the longest name, and its
description
*/
void
ChoiceOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choices, choiceCount);
}

java::String
ChoiceOption::checkDeclaration() const {
    if ( getChoiceName(defaultValue) == nullptr ) {
        return java::String("default value is not one of the choices");
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        for ( int j = i + 1; j < choiceCount; j++ ) {
            if ( strcmp(choices[i].name, choices[j].name) == 0 ) {
                return java::String("choice '") + choices[i].name + "' declared twice";
            }
        }
    }
    return java::String("");
}
