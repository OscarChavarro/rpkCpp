#include "vsdk/toolkit/common/VSDK.h"
#include <string.h>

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
ChoiceOption::findChoice(const String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choices[i].name) ) {
            return i;
        }
    }
    return -1;
}

void
ChoiceOption::appendChoiceNames(StringBuilder &out) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( i > 0 ) {
            out.append(", ");
        }
        out.append(choices[i].name);
    }
}

BOOLEAN
ChoiceOption::parseValues(const String *values, CommandLineDiagnostics &diagnostics) {
    const int index = findChoice(values[0]);
    if ( index < 0 ) {
        StringBuilder problem;
        problem.append("'");
        problem.append(values[0]);
        problem.append("' is not one of ");
        appendChoiceNames(problem);
        reportValueError(diagnostics, problem.toString());
        return FALSE;
    }
    value = choices[index].value;
    return TRUE;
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
    return NULL;
}

void
ChoiceOption::appendDefaultValue(StringBuilder &out) const {
    const char *name = getChoiceName(defaultValue);
    if ( name != NULL ) {
        out.append(name);
    }
}

void
ChoiceOption::appendCurrentValue(StringBuilder &out) const {
    const char *name = getChoiceName(value);
    if ( name != NULL ) {
        out.append(name);
    }
}

/**
One line per choice: its name, padded to the longest name, and its
description
*/
void
ChoiceOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choices, choiceCount);
}

String
ChoiceOption::checkDeclaration() const {
    if ( getChoiceName(defaultValue) == NULL ) {
        return String("default value is not one of the choices");
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        for ( int j = i + 1; j < choiceCount; j++ ) {
            if ( strcmp(choices[i].name, choices[j].name) == 0 ) {
                return String("choice '") + choices[i].name + "' declared twice";
            }
        }
    }
    return String("");
}
