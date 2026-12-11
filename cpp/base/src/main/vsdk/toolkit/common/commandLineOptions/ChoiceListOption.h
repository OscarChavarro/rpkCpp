#ifndef __CHOICE_LIST_OPTION__
#define __CHOICE_LIST_OPTION__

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
    java::ArrayList<int> values;

    int findChoice(const java::String &name) const;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    ChoiceListOption(
        const char *name,
        const char *valueName,
        const char *description,
        const CommandLineChoice *choices,
        int choiceCount);

    int getValueListSize() const;
    int getValueAt(int index) const;
    bool containsValue(int choiceValue) const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
};

#endif
