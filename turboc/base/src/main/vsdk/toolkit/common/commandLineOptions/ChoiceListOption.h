#ifndef __CHOICE_LIST_OPTION__
#define __CHOICE_LIST_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option whose value is a comma separated list of choices
(`--with lights,shadows`). The default is the empty list; a choice may not
appear twice. The values are the `value`s of the chosen choices, in the
order given.
*/
class ChoiceListOption : public CommandLineOption {
  private:
    const CommandLineChoice *choices;
    int choiceCount;
    ArrayList<int> values;

    int findChoice(const String &name) const;

  protected:
    BOOLEAN parseValues(const String *values, CommandLineDiagnostics &diagnostics);

  public:
    ChoiceListOption(
        const char *name,
        const char *valueName,
        const char *description,
        const CommandLineChoice *choices,
        int choiceCount);

    int getValueListSize() const;
    int getValueAt(int index) const;
    BOOLEAN containsValue(int choiceValue) const;

    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
};

#endif
