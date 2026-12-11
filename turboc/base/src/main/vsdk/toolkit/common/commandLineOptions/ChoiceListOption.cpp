#include "vsdk/toolkit/common/VSDK.h"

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
ChoiceListOption::findChoice(const String &name) const {
    for ( int i = 0; i < choiceCount; i++ ) {
        if ( name.equals(choices[i].name) ) {
            return i;
        }
    }
    return -1;
}

BOOLEAN
ChoiceListOption::parseValues(const String *texts, CommandLineDiagnostics &diagnostics) {
    ArrayList<int> parsed;
    const String &text = texts[0];
    int begin = 0;
    while ( begin <= text.length() ) {
        int comma = text.indexOf(',', begin);
        if ( comma < 0 ) {
            comma = text.length();
        }
        const String name = text.substring(begin, comma);
        const int index = findChoice(name);
        if ( index < 0 ) {
            StringBuilder problem;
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
            return FALSE;
        }
        if ( parsed.contains(choices[index].value) ) {
            reportValueError(diagnostics, String("'") + name + "' is given twice");
            return FALSE;
        }
        parsed.add(choices[index].value);
        begin = comma + 1;
    }
    values = parsed;
    return TRUE;
}

int
ChoiceListOption::getValueListSize() const {
    return (int)(values.size());
}

int
ChoiceListOption::getValueAt(int index) const {
    return values.get(index);
}

BOOLEAN
ChoiceListOption::containsValue(int choiceValue) const {
    return values.contains(choiceValue);
}

BOOLEAN
ChoiceListOption::hasValue() const {
    return values.size() > 0;
}

void
ChoiceListOption::appendDefaultValue(StringBuilder & /*out*/) const {
}

void
ChoiceListOption::appendCurrentValue(StringBuilder &out) const {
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
ChoiceListOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const {
    CommandLineChoiceTable::append(out, indent, markdown, choices, choiceCount);
}
