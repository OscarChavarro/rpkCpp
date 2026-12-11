#ifndef __CHOICE_OPTION__
#define __CHOICE_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option whose value is one of a table of choices, matched exactly. The
value is the `value` of the chosen `CommandLineChoice`.
*/
class ChoiceOption : public CommandLineOption {
  private:
    const CommandLineChoice *choices;
    int choiceCount;
    int defaultValue;
    int value;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    /**
    @param choices table of `choiceCount` choices, which must outlive the
    option (a static table)
    @param defaultValue the `value` of one of the choices
    */
    ChoiceOption(
        const char *name,
        const char *valueName,
        const char *description,
        const CommandLineChoice *choices,
        int choiceCount,
        int defaultValue);

    int getValue() const;
    int getDefaultValue() const;
    int getChoiceCount() const;
    const CommandLineChoice &getChoice(int index) const;

    /**
    @return the name of the choice with the given value, or nullptr
    */
    const char *getChoiceName(int choiceValue) const;

    /**
    @return the index of the choice called `name`, or -1
    */
    int findChoice(const java::String &name) const;

    /**
    Appends the names of the choices separated by ", "
    */
    void appendChoiceNames(java::StringBuilder &out) const;

    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
    java::String checkDeclaration() const override;
};

#endif
