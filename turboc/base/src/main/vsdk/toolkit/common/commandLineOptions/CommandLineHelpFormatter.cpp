#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"

void
CommandLineHelpFormatter::appendIndent(StringBuilder &out, int indent) {
    for ( int i = 0; i < indent; i++ ) {
        out.append(' ');
    }
}

int
CommandLineHelpFormatter::getLineWidth() {
    return LINE_WIDTH;
}

/**
Appends the words of `text` in lines of at most LINE_WIDTH columns (a word
longer than a line stays whole), each line indented by `indent` spaces and
ended by a new line
*/
void
CommandLineHelpFormatter::appendWrapped(StringBuilder &out, const String &text, int indent) {
    int column = 0;
    int position = 0;
    const int length = text.length();
    while ( position < length ) {
        while ( position < length && text.charAt(position) == ' ' ) {
            position++;
        }
        if ( position >= length ) {
            break;
        }
        int end = text.indexOf(' ', position);
        if ( end < 0 ) {
            end = length;
        }
        const int wordLength = end - position;
        if ( column > 0 && column + 1 + wordLength > LINE_WIDTH ) {
            out.append('\n');
            column = 0;
        }
        if ( column == 0 ) {
            appendIndent(out, indent);
            column = indent;
        } else {
            out.append(' ');
            column++;
        }
        out.append(text.substring(position, end));
        column += wordLength;
        position = end;
    }
    if ( column > 0 ) {
        out.append('\n');
    }
}

/**
The names of the values, the optional ones between brackets (`MAP [SKILL]`),
and `...` after the ones of an option that takes all the values that follow
*/
String
CommandLineHelpFormatter::valueSynopsis(const CommandLineOption &option) {
    const String &names = option.getValueNames();
    const int minimum = option.getMinimumValueCount();
    const String ending(option.isOpenEnded() ? "..." : "");
    if ( minimum >= option.getValueCount() ) {
        return names + ending;
    }
    int begin = 0;
    for ( int i = 0; i < minimum && begin >= 0; i++ ) {
        begin = names.indexOf(' ', begin);
        if ( begin >= 0 ) {
            begin++;
        }
    }
    if ( begin < 0 ) {
        return names + ending;
    }
    return names.substring(0, begin) + "[" + names.substring(begin) + "]" + ending;
}

/**
`-h, --help`, `--width N`, `--[no-]galerkin-hierarchical`, `-geometry WxH+X+Y`
*/
String
CommandLineHelpFormatter::optionSynopsis(const CommandLineOption &option) {
    StringBuilder text;
    if ( option.getShortName() != '\0' ) {
        text.append('-');
        text.append(option.getShortName());
        text.append(", ");
    }
    if ( option.isNegatable() ) {
        text.append("--[no-]");
        text.append(option.getName());
    } else {
        text.append(option.getSpelling());
    }
    if ( option.getValueCount() > 0 ) {
        text.append(' ');
        text.append(valueSynopsis(option));
    }
    return text.toString();
}

/**
The description, and the default value when the option has one (a flag
only says it when it can be negated)
*/
String
CommandLineHelpFormatter::optionDescription(const CommandLineOption &option) {
    StringBuilder text;
    text.append(option.getDescription());
    if ( option.isRequired() ) {
        if ( text.length() > 0 ) {
            text.append(' ');
        }
        text.append("Required.");
        return text.toString();
    }
    StringBuilder defaultValue;
    if ( option.getValueCount() > 0 || option.isNegatable() ) {
        option.appendDefaultValue(defaultValue);
    }
    if ( defaultValue.length() > 0 ) {
        if ( text.length() > 0 ) {
            text.append(' ');
        }
        text.append("Default: ");
        text.append(defaultValue.toString());
        text.append('.');
    }
    return text.toString();
}

/**
` (with --radiance-method galerkin)` for a group with a requirement
*/
String
CommandLineHelpFormatter::groupCondition(const CommandLineParser &parser, int groupIndex) {
    const CommandLineOptionGroup &group = parser.getGroup(groupIndex);
    if ( !group.hasRequirement() ) {
        return String("");
    }
    /// BORROW: result of `CommandLineOptionGroup::getRequirementSelector`; valid in this function;
    /// never deleted here.
    const ChoiceOption *selectorRef = group.getRequirementSelector();
    /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never deleted here.
    const char *valueRef = selectorRef->getChoiceName(group.getRequirementValue());
    return String(" (with ") + selectorRef->getSpelling() + " " + (valueRef == NULL ? "" : valueRef) + ")";
}

void
CommandLineHelpFormatter::appendHelp(const CommandLineParser &parser, StringBuilder &out) {
    out.append("Usage: ");
    out.append(parser.getProgramName());
    if ( !parser.getOperandsUsage().isEmpty() ) {
        out.append(' ');
        out.append(parser.getOperandsUsage());
    }
    out.append('\n');
    if ( !parser.getDescription().isEmpty() ) {
        out.append('\n');
        appendWrapped(out, parser.getDescription(), 0);
    }
    for ( int g = 0; g < parser.getGroupCount(); g++ ) {
        const CommandLineOptionGroup &group = parser.getGroup(g);
        if ( group.getOptionCount() == 0 ) {
            continue;
        }
        out.append('\n');
        appendWrapped(out, group.getTitle() + groupCondition(parser, g) + ":", 0);
        for ( int i = 0; i < group.getOptionCount(); i++ ) {
            const CommandLineOption &option = group.getOption(i);
            appendIndent(out, 2);
            out.append(optionSynopsis(option));
            out.append('\n');
            appendWrapped(out, optionDescription(option), 6);
            option.appendHelpDetails(out, String("        "), FALSE);
        }
    }
}

void
CommandLineHelpFormatter::appendMarkdown(const CommandLineParser &parser, StringBuilder &out) {
    out.append("Usage: `");
    out.append(parser.getProgramName());
    if ( !parser.getOperandsUsage().isEmpty() ) {
        out.append(' ');
        out.append(parser.getOperandsUsage());
    }
    out.append("`\n");
    if ( !parser.getDescription().isEmpty() ) {
        out.append('\n');
        out.append(parser.getDescription());
        out.append('\n');
    }
    for ( int g = 0; g < parser.getGroupCount(); g++ ) {
        const CommandLineOptionGroup &group = parser.getGroup(g);
        if ( group.getOptionCount() == 0 ) {
            continue;
        }
        out.append("\n### ");
        out.append(group.getTitle());
        out.append("\n\n");
        if ( group.hasRequirement() ) {
            /// BORROW: result of `CommandLineOptionGroup::getRequirementSelector`; valid in this
            /// function; never deleted here.
            const ChoiceOption *selectorRef = group.getRequirementSelector();
            /// BORROW: result of `ChoiceOption::getChoiceName`; valid in this function; never
            /// deleted here.
            const char *valueRef = selectorRef->getChoiceName(group.getRequirementValue());
            out.append("Only with `");
            out.append(selectorRef->getSpelling());
            out.append(' ');
            out.append(valueRef == NULL ? "" : valueRef);
            out.append("`.\n\n");
        }
        for ( int i = 0; i < group.getOptionCount(); i++ ) {
            const CommandLineOption &option = group.getOption(i);
            out.append("- `");
            out.append(optionSynopsis(option));
            out.append("`: ");
            out.append(optionDescription(option));
            out.append('\n');
            StringBuilder details;
            option.appendHelpDetails(details, String("  - "), TRUE);
            out.append(details.toString());
        }
    }
}

BOOLEAN
CommandLineHelpFormatter::needsQuotes(const String &text) {
    if ( text.isEmpty() ) {
        return TRUE;
    }
    for ( int i = 0; i < text.length(); i++ ) {
        const char c = text.charAt(i);
        const BOOLEAN plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
            || c == '-' || c == '_' || c == '.' || c == '/' || c == ',' || c == ':' || c == '+' || c == '=' || c == '@'
            || c == '%';
        if ( !plain ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
Appends `text` for a POSIX shell: as it is, or between single quotes
*/
void
CommandLineHelpFormatter::appendQuoted(StringBuilder &out, const String &text) {
    if ( !needsQuotes(text) ) {
        out.append(text);
        return;
    }
    out.append('\'');
    for ( int i = 0; i < text.length(); i++ ) {
        if ( text.charAt(i) == '\'' ) {
            out.append("'\\''");
        } else {
            out.append(text.charAt(i));
        }
    }
    out.append('\'');
}

/**
Appends the option and the values of `text`, separated by spaces, in a line
of their own
*/
void
CommandLineHelpFormatter::appendOptionValues(
    StringBuilder &out,
    const CommandLineOption &option,
    const String &text)
{
    out.append(" \\\n    ");
    out.append(option.getSpelling());
    if ( option.getValueCount() == 1 ) {
        out.append(' ');
        appendQuoted(out, text);
        return;
    }
    // Several values, separated by single spaces
    int begin = 0;
    while ( begin <= text.length() ) {
        int end = text.indexOf(' ', begin);
        if ( end < 0 ) {
            end = text.length();
        }
        out.append(' ');
        appendQuoted(out, text.substring(begin, end));
        begin = end + 1;
    }
}

void
CommandLineHelpFormatter::appendConfiguration(
    const CommandLineParser &parser,
    const CommandLineParseResult &result,
    StringBuilder &out)
{
    out.append(parser.getProgramName());
    BOOLEAN openEnded = FALSE;
    // The first group holds --help and --print-configuration
    for ( int g = 1; g < parser.getGroupCount(); g++ ) {
        const CommandLineOptionGroup &group = parser.getGroup(g);
        if ( !group.isApplicable() ) {
            continue;
        }
        for ( int i = 0; i < group.getOptionCount(); i++ ) {
            const CommandLineOption &option = group.getOption(i);
            if ( !option.hasValue() ) {
                continue;
            }
            if ( option.getValueCount() == 0 ) {
                StringBuilder value;
                option.appendCurrentValue(value);
                // A flag: on, or off when it can be negated
                const BOOLEAN on = value.toString().equals("on");
                if ( !on && !option.isNegatable() ) {
                    continue;
                }
                out.append(" \\\n    ");
                if ( on ) {
                    out.append(option.getSpelling());
                } else {
                    out.append(String("--no-") + option.getName());
                }
                openEnded = FALSE;
                continue;
            }
            openEnded = option.isOpenEnded();
            if ( openEnded ) {
                out.append(" \\\n    ");
                out.append(option.getSpelling());
                for ( int k = 0; k < option.getOccurrenceCount(); k++ ) {
                    StringBuilder text;
                    option.appendOccurrence(k, text);
                    out.append(' ');
                    appendQuoted(out, text.toString());
                }
                continue;
            }
            for ( int k = 0; k < option.getOccurrenceCount(); k++ ) {
                StringBuilder text;
                option.appendOccurrence(k, text);
                appendOptionValues(out, option, text.toString());
            }
        }
    }
    if ( openEnded && result.getOperandCount() > 0 ) {
        // Otherwise the last option would take the operands
        out.append(" \\\n    --");
    }
    for ( int i = 0; i < result.getOperandCount(); i++ ) {
        out.append(" \\\n    ");
        appendQuoted(out, result.getOperand(i));
    }
    out.append('\n');
}
