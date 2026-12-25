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
    /// BORROW: static table of the program; must outlive this option; never deleted here.
    const CommandLineChoice *choicesRef;
    int choiceCount;
    ArrayList<int> values;

    int findChoice(const String &name) const;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `valueNameRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    /// BORROW: `choicesRef`: kept in attribute `choicesRef` (see its owner); never deleted here.
    ChoiceListOption(
        const char *nameRef,
        const char *valueNameRef,
        const char *descriptionRef,
        const CommandLineChoice *choicesRef,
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
