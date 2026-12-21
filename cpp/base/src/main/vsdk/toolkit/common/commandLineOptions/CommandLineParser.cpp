#include "java/lang/System.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.h"

CommandLineParser::CommandLineParser(const char *programName, const char *operandsUsage):
    programName(programName),
    operandsUsage(operandsUsage == nullptr ? "" : operandsUsage),
    description(""),
    standardOptions(),
    groups(),
    minimumOperands(0),
    maximumOperands(0),
    unknownOptionPolicy(REJECT_UNKNOWN_OPTIONS),
    repetitionPolicy(LAST_OCCURRENCE_WINS),
    caseInsensitiveNames(false),
    systemPropertiesEnabled(false)
{
    groups.add(&standardOptions);
}

CommandLineParser::~CommandLineParser() {
}

void
CommandLineParser::setDescription(const char *text) {
    description = text;
}

void
CommandLineParser::setOperandCount(int minimum, int maximum) {
    minimumOperands = minimum;
    maximumOperands = maximum;
}

void
CommandLineParser::setUnknownOptionPolicy(UnknownOptionPolicy policy) {
    unknownOptionPolicy = policy;
}

void
CommandLineParser::setRepetitionPolicy(RepetitionPolicy policy) {
    repetitionPolicy = policy;
}

void
CommandLineParser::enableCaseInsensitiveNames() {
    caseInsensitiveNames = true;
}

void
CommandLineParser::enablePrintConfiguration() {
    standardOptions.enablePrintConfiguration();
}

void
CommandLineParser::enableSystemProperties() {
    systemPropertiesEnabled = true;
}

const java::String &
CommandLineParser::getProgramName() const {
    return programName;
}

const java::String &
CommandLineParser::getOperandsUsage() const {
    return operandsUsage;
}

const java::String &
CommandLineParser::getDescription() const {
    return description;
}

int
CommandLineParser::getGroupCount() const {
    return static_cast<int>(groups.size());
}

const CommandLineOptionGroup &
CommandLineParser::getGroup(int index) const {
    return *groups.get(index);
}

bool
CommandLineParser::haveSameName(const java::String &a, const java::String &b) const {
    return caseInsensitiveNames ? a.equalsIgnoreCase(b) : a.equals(b);
}

/**
Whether two options are written the same way: the same name, the same letter,
or the letter of one and the one letter name of the other
*/
bool
CommandLineParser::clash(const CommandLineOption &a, const CommandLineOption &b) const {
    if ( haveSameName(a.getSpelling(), b.getSpelling()) ) {
        return true;
    }
    if ( a.getShortName() != '\0' && (a.getShortName() == b.getShortName()
         || b.getSpelling().equals(java::String("-") + a.getShortName())) ) {
        return true;
    }
    return b.getShortName() != '\0' && a.getSpelling().equals(java::String("-") + b.getShortName());
}

CommandLineOption *
CommandLineParser::findLongOption(const java::String &name) const {
    for ( int g = 0; g < groups.size(); g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        for ( int i = 0; i < group->getOptionCount(); i++ ) {
            CommandLineOption &option = group->getOption(i);
            if ( !option.isToolkitNative() && haveSameName(option.getName(), name) ) {
                return &option;
            }
        }
    }
    return nullptr;
}

CommandLineOption *
CommandLineParser::findNativeOption(const java::String &name) const {
    for ( int g = 0; g < groups.size(); g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        for ( int i = 0; i < group->getOptionCount(); i++ ) {
            CommandLineOption &option = group->getOption(i);
            if ( option.isToolkitNative() && haveSameName(option.getName(), name) ) {
                return &option;
            }
        }
    }
    return nullptr;
}

CommandLineOption *
CommandLineParser::findShortOption(char letter) const {
    for ( int g = 0; g < groups.size(); g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        for ( int i = 0; i < group->getOptionCount(); i++ ) {
            CommandLineOption &option = group->getOption(i);
            if ( option.getShortName() != '\0' && option.getShortName() == letter ) {
                return &option;
            }
        }
    }
    return nullptr;
}

/**
The option of an argument with a single dash: a letter (`-o`), or the name of
a native option (`-geometry`, `-2`)
*/
CommandLineOption *
CommandLineParser::findSingleDashOption(const java::String &argument) const {
    CommandLineOption *option = argument.length() == 2 ? findShortOption(argument.charAt(1)) : nullptr;
    return option != nullptr ? option : findNativeOption(argument.substring(1));
}

void
CommandLineParser::checkOptionDeclaration(const CommandLineOption &option) const {
    const java::String problem = option.checkDeclaration();
    if ( !problem.isEmpty() ) {
        Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
            java::String("option '") + option.getSpelling() + "': " + problem);
    }
    if ( option.getValueCount() > MAXIMUM_VALUE_COUNT ) {
        Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
            java::String("option '") + option.getSpelling() + "' takes too many values");
    }
    if ( option.getMinimumValueCount() < 0 || option.getMinimumValueCount() > option.getValueCount() ) {
        Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
            java::String("option '") + option.getSpelling() + "' has a wrong number of optional values");
    }
    bool duplicated = false;
    for ( int g = 0; g < groups.size() && !duplicated; g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        for ( int i = 0; i < group->getOptionCount() && !duplicated; i++ ) {
            duplicated = clash(option, group->getOption(i));
        }
    }
    if ( duplicated ) {
        Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
            java::String("option '") + option.getSpelling() + "' declared twice");
    }
}

void
CommandLineParser::addGroup(CommandLineOptionGroup &group) {
    for ( int g = 0; g < groups.size(); g++ ) {
        if ( groups.get(g) == &group ) {
            Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
                java::String("group '") + group.getName() + "' registered twice");
            return;
        }
    }
    for ( int i = 0; i < group.getOptionCount(); i++ ) {
        checkOptionDeclaration(group.getOption(i));
        // Two options of the same group with the same name
        for ( int j = 0; j < i; j++ ) {
            const CommandLineOption &a = group.getOption(i);
            const CommandLineOption &b = group.getOption(j);
            if ( clash(a, b) ) {
                Logger::reportMessage("CommandLineParser", Logger::FATAL_ERROR, "addGroup",
                    java::String("option '") + a.getSpelling() + "' declared twice");
            }
        }
    }
    groups.add(&group);
}

/**
Levenshtein distance between two texts
*/
int
CommandLineParser::editDistance(const java::String &a, const java::String &b) {
    const int n = a.length();
    const int m = b.length();
    int *previous = new int[m + 1];
    int *current = new int[m + 1];
    for ( int j = 0; j <= m; j++ ) {
        previous[j] = j;
    }
    for ( int i = 1; i <= n; i++ ) {
        current[0] = i;
        for ( int j = 1; j <= m; j++ ) {
            const int substitution = previous[j - 1] + (a.charAt(i - 1) == b.charAt(j - 1) ? 0 : 1);
            const int deletion = previous[j] + 1;
            const int insertion = current[j - 1] + 1;
            int best = substitution < deletion ? substitution : deletion;
            if ( insertion < best ) {
                best = insertion;
            }
            current[j] = best;
        }
        int *swap = previous;
        previous = current;
        current = swap;
    }
    const int distance = previous[m];
    delete[] previous;
    delete[] current;
    return distance;
}

/**
@return the spelling of the registered option nearest to `spelling`, or an
empty text when none is near enough to be a likely typing error
*/
java::String
CommandLineParser::nearestSpelling(const java::String &spelling) const {
    java::String best("");
    int bestDistance = spelling.length() / 3;
    if ( bestDistance < 2 ) {
        bestDistance = 2;
    }
    bestDistance++;
    for ( int g = 0; g < groups.size(); g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        for ( int i = 0; i < group->getOptionCount(); i++ ) {
            const java::String candidate = group->getOption(i).getSpelling();
            const int distance = editDistance(spelling, candidate);
            if ( distance < bestDistance ) {
                bestDistance = distance;
                best = candidate;
            }
        }
    }
    return best;
}

/**
A negative number (`-5`, `-.5`) is an operand or a value, not an option
*/
bool
CommandLineParser::looksLikeNumber(const java::String &text) {
    if ( text.length() < 2 || text.charAt(0) != '-' ) {
        return false;
    }
    const char c = text.charAt(1);
    return (c >= '0' && c <= '9') || c == '.';
}

/**
Whether the argument is an option, known or not, and not a value: a dash and
a name, and not a number, unless a native option has that name (`-2`)
*/
bool
CommandLineParser::looksLikeOption(const java::String &argument) const {
    if ( argument.length() < 2 || argument.charAt(0) != '-' ) {
        return false;
    }
    return !looksLikeNumber(argument) || findSingleDashOption(argument) != nullptr;
}

void
CommandLineParser::keepOrReject(const java::String &argument, int argumentIndex, CommandLineParseResult &result) const {
    if ( unknownOptionPolicy == KEEP_UNKNOWN_OPTIONS ) {
        result.addKeptArgument(argument, argumentIndex);
        return;
    }
    java::String name = argument;
    const int equals = argument.indexOf('=');
    if ( equals > 0 ) {
        name = argument.substring(0, equals);
    }
    java::String message = java::String("unknown option '") + name + "'";
    const java::String suggestion = nearestSpelling(name);
    if ( !suggestion.isEmpty() ) {
        message = message + "; did you mean '" + suggestion + "'?";
    }
    if ( unknownOptionPolicy == WARN_ABOUT_UNKNOWN_OPTIONS ) {
        result.getDiagnostics().addWarning(message);
    } else {
        result.getDiagnostics().addError(message);
    }
}

void
CommandLineParser::addOperand(const java::String &argument, int argumentIndex, CommandLineParseResult &result) const {
    if ( unknownOptionPolicy == KEEP_UNKNOWN_OPTIONS && maximumOperands == 0 ) {
        result.addKeptArgument(argument, argumentIndex);
        return;
    }
    result.addOperand(argument);
}

/**
Adds the option to the ones `taken` in this parse.
@return true when it was there and only the first time counts
*/
bool
CommandLineParser::isIgnoredRepetition(
    const CommandLineOption &option,
    java::ArrayList<const CommandLineOption *> &taken,
    CommandLineParseResult &result) const
{
    if ( repetitionPolicy != FIRST_OCCURRENCE_WINS ) {
        return false;
    }
    for ( int i = 0; i < taken.size(); i++ ) {
        if ( taken.get(i) == &option ) {
            if ( option.getValueCount() > 0 || option.isNegatable() ) {
                result.getDiagnostics().addWarning(java::String("option '") + option.getSpelling()
                    + "' is given several times: only the first one counts");
            }
            return true;
        }
    }
    taken.add(&option);
    return false;
}

/**
Gives the option the values that follow it at `position`: the ones it needs,
and the optional ones up to the next option.
@return the number of arguments taken
*/
int
CommandLineParser::takeValues(
    CommandLineOption &option,
    const java::ArrayList<java::String> &arguments,
    const java::ArrayList<int> &argumentIndices,
    int position,
    java::ArrayList<const CommandLineOption *> &taken,
    CommandLineParseResult &result) const
{
    const int minimum = option.getMinimumValueCount();
    const java::String &spelling = arguments.get(position);
    if ( position + minimum >= arguments.size() ) {
        result.getDiagnostics().addError(java::String::format("option '%s' needs %s%d value%s (%s)",
            spelling.c_str(), minimum < option.getValueCount() ? "at least " : "", minimum,
            minimum == 1 ? "" : "s", option.getValueNames().c_str()));
        return static_cast<int>(arguments.size()) - position - 1;
    }
    int count = minimum;
    while ( count < option.getValueCount() && position + count + 1 < arguments.size()
            && !looksLikeOption(arguments.get(position + count + 1)) ) {
        count++;
    }
    const bool ignored = isIgnoredRepetition(option, taken, result);
    if ( !ignored ) {
        java::String values[MAXIMUM_VALUE_COUNT];
        for ( int k = 0; k < count; k++ ) {
            values[k] = arguments.get(position + 1 + k);
        }
        option.parse(values, count, result.getDiagnostics());
    }
    while ( option.isOpenEnded() && position + count + 1 < arguments.size()
            && !looksLikeOption(arguments.get(position + count + 1)) ) {
        count++;
        if ( !ignored ) {
            option.parse(&arguments.get(position + count), 1, result.getDiagnostics());
        }
    }
    if ( option.isPassedToToolkit() ) {
        for ( int k = 0; k <= count; k++ ) {
            result.addKeptArgument(arguments.get(position + k), argumentIndices.get(position + k));
        }
    }
    return count;
}

/**
Gives the option the values written after `=`: the whole text for one
value, the pieces between commas for several
*/
void
CommandLineParser::takeAttachedValues(CommandLineOption &option, const java::String &text, CommandLineParseResult &result) const {
    const int count = option.getValueCount();
    if ( count == 0 ) {
        result.getDiagnostics().addError(java::String("option '") + option.getSpelling() + "' takes no value");
        return;
    }
    java::String values[MAXIMUM_VALUE_COUNT];
    int found = 1;
    if ( count == 1 ) {
        values[0] = text;
    } else {
        CommandLineValueParser::splitAtCommas(text, values, MAXIMUM_VALUE_COUNT, &found);
    }
    if ( found < option.getMinimumValueCount() || found > count ) {
        result.getDiagnostics().addError(java::String::format("option '%s' needs %d values separated by commas (%s)",
            option.getSpelling().c_str(), count, option.getValueNames().c_str()));
        return;
    }
    option.parse(values, found, result.getDiagnostics());
}

void
CommandLineParser::parseArguments(
    const java::ArrayList<java::String> &arguments,
    const java::ArrayList<int> &argumentIndices,
    CommandLineParseResult &result) const
{
    bool optionsEnded = false;
    java::ArrayList<const CommandLineOption *> taken;
    for ( int i = 0; i < arguments.size(); i++ ) {
        const java::String &argument = arguments.get(i);
        const int argumentIndex = argumentIndices.get(i);
        if ( optionsEnded ) {
            addOperand(argument, argumentIndex, result);
            continue;
        }
        if ( argument.equals("--") ) {
            optionsEnded = true;
            continue;
        }
        if ( argument.startsWith("--") ) {
            const java::String body = argument.substring(2);
            const int equals = body.indexOf('=');
            const java::String name = equals < 0 ? body : body.substring(0, equals);
            CommandLineOption *option = findLongOption(name);
            if ( option == nullptr && name.length() > 3 && haveSameName(name.substring(0, 3), java::String("no-")) ) {
                CommandLineOption *negatable = findLongOption(name.substring(3));
                if ( negatable != nullptr && negatable->isNegatable() ) {
                    if ( equals >= 0 ) {
                        result.getDiagnostics().addError(java::String("option '--") + name + "' takes no value");
                    } else if ( !isIgnoredRepetition(*negatable, taken, result) ) {
                        negatable->negate();
                    }
                    continue;
                }
            }
            if ( option == nullptr ) {
                keepOrReject(argument, argumentIndex, result);
                continue;
            }
            if ( equals >= 0 ) {
                if ( !isIgnoredRepetition(*option, taken, result) ) {
                    takeAttachedValues(*option, body.substring(equals + 1), result);
                }
            } else if ( option->getValueCount() == 0 ) {
                if ( !isIgnoredRepetition(*option, taken, result) ) {
                    option->parse(nullptr, 0, result.getDiagnostics());
                }
            } else {
                i += takeValues(*option, arguments, argumentIndices, i, taken, result);
            }
            continue;
        }
        if ( looksLikeOption(argument) ) {
            if ( systemPropertiesEnabled && argument.startsWith("-D") && argument.length() > 2 ) {
                const java::String definition = argument.substring(2);
                const int equals = definition.indexOf('=');
                if ( equals < 0 ) {
                    java::System::setProperty(definition, "true");
                } else {
                    java::System::setProperty(definition.substring(0, equals), definition.substring(equals + 1));
                }
                continue;
            }
            CommandLineOption *option = findSingleDashOption(argument);
            if ( option == nullptr ) {
                keepOrReject(argument, argumentIndex, result);
                continue;
            }
            if ( option->getValueCount() == 0 ) {
                if ( !isIgnoredRepetition(*option, taken, result) ) {
                    option->parse(nullptr, 0, result.getDiagnostics());
                }
                if ( option->isPassedToToolkit() ) {
                    result.addKeptArgument(argument, argumentIndex);
                }
            } else {
                i += takeValues(*option, arguments, argumentIndices, i, taken, result);
            }
            continue;
        }
        addOperand(argument, argumentIndex, result);
    }
}

/**
Required options missing from the groups that apply are errors; options
of a group whose requirement is not met have no effect: a warning for each
one given
*/
void
CommandLineParser::checkRequirements(CommandLineParseResult &result) const {
    for ( int g = 0; g < groups.size(); g++ ) {
        const CommandLineOptionGroup *group = groups.get(g);
        if ( group->isApplicable() ) {
            for ( int i = 0; i < group->getOptionCount(); i++ ) {
                const CommandLineOption &option = group->getOption(i);
                if ( option.isRequired() && !option.isPresent() ) {
                    result.getDiagnostics().addError(java::String("missing required option '")
                        + option.getSpelling() + "'");
                }
            }
            continue;
        }
        const ChoiceOption *selector = group->getRequirementSelector();
        const char *required = selector->getChoiceName(group->getRequirementValue());
        for ( int i = 0; i < group->getOptionCount(); i++ ) {
            const CommandLineOption &option = group->getOption(i);
            if ( option.isGiven() ) {
                result.getDiagnostics().addWarning(java::String("option '") + option.getSpelling()
                    + "' has no effect: it applies only with " + selector->getSpelling() + " "
                    + (required == nullptr ? "" : required));
            }
        }
    }
}

CommandLineParseResult
CommandLineParser::parseList(const java::ArrayList<java::String> &arguments, const java::ArrayList<int> &argumentIndices) {
    CommandLineParseResult result;
    parseArguments(arguments, argumentIndices, result);

    if ( result.getOperandCount() < minimumOperands ) {
        result.getDiagnostics().addError(java::String("missing operand (usage: ") + programName + " "
            + operandsUsage + ")");
    } else if ( maximumOperands != UNLIMITED_OPERANDS && result.getOperandCount() > maximumOperands ) {
        result.getDiagnostics().addError(java::String("unexpected operand '")
            + result.getOperand(maximumOperands) + "'");
    }
    checkRequirements(result);

    if ( standardOptions.isHelpRequested() ) {
        result.setStatus(CommandLineParseResult::HELP_REQUESTED);
    } else if ( result.getDiagnostics().hasErrors() ) {
        result.setStatus(CommandLineParseResult::ERROR_FOUND);
    } else if ( standardOptions.isConfigurationRequested() ) {
        result.setStatus(CommandLineParseResult::CONFIGURATION_REQUESTED);
    } else {
        result.setStatus(CommandLineParseResult::OK);
    }
    return result;
}

CommandLineParseResult
CommandLineParser::parse(const java::ArrayList<java::String> &arguments) {
    java::ArrayList<int> indices;
    for ( int i = 0; i < arguments.size(); i++ ) {
        indices.add(-1);
    }
    return parseList(arguments, indices);
}

CommandLineParseResult
CommandLineParser::parse(int argc, char **argv) {
    java::ArrayList<java::String> arguments;
    java::ArrayList<int> indices;
    for ( int i = 1; i < argc; i++ ) {
        if ( argv[i] != nullptr ) {
            arguments.add(java::String(argv[i]));
            indices.add(i);
        }
    }
    return parseList(arguments, indices);
}

bool
CommandLineParser::reportOutcome(const CommandLineParser &parser, const CommandLineParseResult &result, int *exitCode) {
    const CommandLineDiagnostics &diagnostics = result.getDiagnostics();
    java::StringBuilder text;
    switch ( result.getStatus() ) {
      case CommandLineParseResult::HELP_REQUESTED:
        CommandLineHelpFormatter::appendHelp(parser, text);
        java::System::out.print(text.toString().c_str());
        java::System::out.flush();
        *exitCode = EXIT_CODE_SUCCESS;
        return true;
      case CommandLineParseResult::CONFIGURATION_REQUESTED:
        CommandLineHelpFormatter::appendConfiguration(parser, result, text);
        java::System::out.print(text.toString().c_str());
        java::System::out.flush();
        *exitCode = EXIT_CODE_SUCCESS;
        return true;
      default:
        break;
    }
    for ( int i = 0; i < diagnostics.size(); i++ ) {
        java::System::err.printf("%s: %s: %s\n", parser.getProgramName().c_str(),
            diagnostics.isError(i) ? "error" : "warning", diagnostics.getMessage(i).c_str());
    }
    if ( result.getStatus() == CommandLineParseResult::ERROR_FOUND ) {
        java::System::err.printf("Try '%s --help'.\n", parser.getProgramName().c_str());
        java::System::err.flush();
        *exitCode = EXIT_CODE_USAGE_ERROR;
        return true;
    }
    java::System::err.flush();
    *exitCode = EXIT_CODE_SUCCESS;
    return false;
}
