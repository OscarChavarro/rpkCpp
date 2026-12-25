#include "vsdk/toolkit/common/VSDK.h"
#include <string.h>

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"

ChoiceOption::ChoiceOption(
    const char *nameRef,
    const char *valueNameRef,
    const char *descriptionRef,
    const CommandLineChoice *choicesRef,
    int choiceCount,
    int defaultValue):
    CommandLineOption(nameRef, 1, valueNameRef, descriptionRef),
    choicesRef(choicesRef),
    choiceCount(choiceCount),
    defaultValue(defaultValue),
    value(defaultValue)
{
}

int
ChoiceOption::findChoice(const String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choicesRef[i].getName()) ) {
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
        out.append(choicesRef[i].getName());
    }
}

BOOLEAN
ChoiceOption::parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) {
    const int index = findChoice(valuesRef[0]);
    if ( index < 0 ) {
        StringBuilder problem;
        problem.append("'");
        problem.append(valuesRef[0]);
        problem.append("' is not one of ");
        appendChoiceNames(problem);
        reportValueError(diagnostics, problem.toString());
        return FALSE;
    }
    value = choicesRef[index].getValue();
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
    return choicesRef[index];
}

const char *
ChoiceOption::getChoiceName(int choiceValue) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( choicesRef[i].getValue() == choiceValue ) {
            return choicesRef[i].getName();
        }
    }
    return NULL;
}

void
ChoiceOption::appendDefaultValue(StringBuilder &out) const {
    /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never deleted here.
    const char *nameRef = getChoiceName(defaultValue);
    if ( nameRef != NULL ) {
        out.append(nameRef);
    }
}

void
ChoiceOption::appendCurrentValue(StringBuilder &out) const {
    /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never deleted here.
    const char *nameRef = getChoiceName(value);
    if ( nameRef != NULL ) {
        out.append(nameRef);
    }
}

/**
One line per choice: its name, padded to the longest name, and its
description
*/
void
ChoiceOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choicesRef, choiceCount);
}

String
ChoiceOption::checkDeclaration() const {
    if ( getChoiceName(defaultValue) == NULL ) {
        return String("default value is not one of the choices");
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        for ( int j = i + 1; j < choiceCount; j++ ) {
            if ( strcmp(choicesRef[i].getName(), choicesRef[j].getName()) == 0 ) {
                return String("choice '") + choicesRef[i].getName() + "' declared twice";
            }
        }
    }
    return String("");
}
