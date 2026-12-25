#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"

CommandLineOptionGroup::CommandLineOptionGroup(const char *nameRef, const char *titleRef):
    name(nameRef),
    title(titleRef),
    options(),
    requirementSelectorRef(NULL),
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
    requirementSelectorRef = &selector;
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
    return requirementSelectorRef != NULL;
}

const ChoiceOption *
CommandLineOptionGroup::getRequirementSelector() const {
    return requirementSelectorRef;
}

int
CommandLineOptionGroup::getRequirementValue() const {
    return requirementValue;
}

BOOLEAN
CommandLineOptionGroup::isApplicable() const {
    return requirementSelectorRef == NULL || requirementSelectorRef->getValue() == requirementValue;
}
