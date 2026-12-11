#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"

CommandLineOptionGroup::CommandLineOptionGroup(const char *name, const char *title):
    name(name),
    title(title),
    options(),
    requirementSelector(nullptr),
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

const java::String &
CommandLineOptionGroup::getName() const {
    return name;
}

const java::String &
CommandLineOptionGroup::getTitle() const {
    return title;
}

int
CommandLineOptionGroup::getOptionCount() const {
    return static_cast<int>(options.size());
}

CommandLineOption &
CommandLineOptionGroup::getOption(int index) const {
    return *options.get(index);
}

bool
CommandLineOptionGroup::hasRequirement() const {
    return requirementSelector != nullptr;
}

const ChoiceOption *
CommandLineOptionGroup::getRequirementSelector() const {
    return requirementSelector;
}

int
CommandLineOptionGroup::getRequirementValue() const {
    return requirementValue;
}

bool
CommandLineOptionGroup::isApplicable() const {
    return requirementSelector == nullptr || requirementSelector->getValue() == requirementValue;
}
