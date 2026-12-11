#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"

CommandLineOptionGroup::CommandLineOptionGroup(const char *name, const char *title):
    name(name),
    title(title),
    options(),
    requirementSelector(NULL),
    requirementValue(0)
{
}

CommandLineOptionGroup::~CommandLineOptionGroup() {
}

void
CommandLineOptionGroup::addOption(CommandLineOption &option) {
    options.add(&option);
}

void
CommandLineOptionGroup::setRequirement(const ChoiceOption &selector, int value) {
    requirementSelector = &selector;
    requirementValue = value;
}

const String &
CommandLineOptionGroup::getName() const {
    return name;
}

const String &
CommandLineOptionGroup::getTitle() const {
    return title;
}

int
CommandLineOptionGroup::getOptionCount() const {
    return (int)(options.size());
}

CommandLineOption &
CommandLineOptionGroup::getOption(int index) const {
    return *options.get(index);
}

BOOLEAN
CommandLineOptionGroup::hasRequirement() const {
    return requirementSelector != NULL;
}

const ChoiceOption *
CommandLineOptionGroup::getRequirementSelector() const {
    return requirementSelector;
}

int
CommandLineOptionGroup::getRequirementValue() const {
    return requirementValue;
}

BOOLEAN
CommandLineOptionGroup::isApplicable() const {
    return requirementSelector == NULL || requirementSelector->getValue() == requirementValue;
}
