
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"

ChoiceListOption::ChoiceListOption(
    const char *name,
    const char *valueName,
    const char *description,
    const CommandLineChoice *choices,
    int choiceCount):
    CommandLineOption(name, 1, valueName, description),
    choices(choices),
    choiceCount(choiceCount),
    values()
{
}

int
ChoiceListOption::findChoice(const java::String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choices[i].name) ) {
            return i;
        }
    }
    return -1;
}

bool
ChoiceListOption::parseValues(const java::String *texts, CommandLineDiagnostics &diagnostics) {
    java::ArrayList<int> parsed;
    const java::String &text = texts[0];
    int begin = 0;
    while ( begin <= text.length() ) {
        int comma = text.indexOf(',', begin);
        if ( comma < 0 ) {
            comma = text.length();
        }
        const java::String name = text.substring(begin, comma);
        const int index = findChoice(name);
        if ( index < 0 ) {
            java::StringBuilder problem;
            problem.append("'");
            problem.append(name);
            problem.append("' is not one of ");
            for ( int i = 0; i < choiceCount; i++ ) {
                if ( i > 0 ) {
                    problem.append(", ");
                }
                problem.append(choices[i].name);
            }
            reportValueError(diagnostics, problem.toString());
            return false;
        }
        if ( parsed.contains(choices[index].value) ) {
            reportValueError(diagnostics, java::String("'") + name + "' is given twice");
            return false;
        }
        parsed.add(choices[index].value);
        begin = comma + 1;
    }
    values = parsed;
    return true;
}

int
ChoiceListOption::getValueListSize() const {
    return static_cast<int>(values.size());
}

int
ChoiceListOption::getValueAt(int index) const {
    return values.get(index);
}

bool
ChoiceListOption::containsValue(int choiceValue) const {
    return values.contains(choiceValue);
}

bool
ChoiceListOption::hasValue() const {
    return values.size() > 0;
}

void
ChoiceListOption::appendDefaultValue(java::StringBuilder & /*out*/) const {
}

void
ChoiceListOption::appendCurrentValue(java::StringBuilder &out) const {
    for ( int i = 0; i < values.size(); i++ ) {
        if ( i > 0 ) {
            out.append(',');
        }
        for ( int j = 0; j < choiceCount; j++ ) {
            if ( choices[j].value == values.get(i) ) {
                out.append(choices[j].name);
                break;
            }
        }
    }
}

void
ChoiceListOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choices, choiceCount);
}
