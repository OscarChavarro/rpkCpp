#ifndef __COMMAND_LINE_OPTION_GROUP__
#define __COMMAND_LINE_OPTION_GROUP__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
A named group of options, listed together in the help. A program declares
one subclass per group: the options are private members of the subclass,
registered with `addOption` in its constructor (the group does not own
them), and the subclass offers getters and methods that write the values
to the program's configuration objects.

A group may apply only when a choice option, the selector of a module, has
a given value (`setRequirement`): its options are then the module's options,
and the parser warns when one of them is given while another module is
selected.
*/
class CommandLineOptionGroup {
  private:
    String name;
    String title;
    ArrayList<CommandLineOption *> options;
    const ChoiceOption *requirementSelector;
    int requirementValue;

    // Options are registered by address: a group is not copied
    CommandLineOptionGroup(const CommandLineOptionGroup &other);
    CommandLineOptionGroup &operator=(const CommandLineOptionGroup &other);

  protected:
    void addOption(CommandLineOption &option);

    /**
    The group applies only when `selector` has the value `value`
    */
    void setRequirement(const ChoiceOption &selector, int value);

  public:
    /**
    @param name short identifier of the group (used by the Markdown
    reference)
    @param title heading of the group in the help
    */
    CommandLineOptionGroup(const char *name, const char *title);
    virtual ~CommandLineOptionGroup();

    const String &getName() const;
    const String &getTitle() const;
    int getOptionCount() const;
    CommandLineOption &getOption(int index) const;

    BOOLEAN hasRequirement() const;
    const ChoiceOption *getRequirementSelector() const;
    int getRequirementValue() const;

    /**
    @return TRUE when the group has no requirement or its selector has the
    required value
    */
    BOOLEAN isApplicable() const;
};

#endif
