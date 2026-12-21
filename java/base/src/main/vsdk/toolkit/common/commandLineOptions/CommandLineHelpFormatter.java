package vsdk.toolkit.common.commandLineOptions;

/**
Writes what a program says about its command line, from the declarations
of its options: the help text (wrapped at 79 columns), the Markdown
reference for the documentation, and the `--print-configuration` text.
The output depends only on the declarations and the values, never on the
locale or the platform, so that the help texts of the C++, Java,
TypeScript and Turbo C++ ports are the same, byte for byte.
*/
public final class CommandLineHelpFormatter
{
    private static final int LINE_WIDTH = 79;

    private CommandLineHelpFormatter()
    {
    }

    private static void appendIndent(StringBuilder out, int indent)
    {
        for ( int i = 0; i < indent; i++ ) {
            out.append(' ');
        }
    }

    /**
    Width, in columns, of the lines of the help
    */
    public static int getLineWidth()
    {
        return LINE_WIDTH;
    }

    /**
    Appends the words of `text` in lines of at most LINE_WIDTH columns (a word
    longer than a line stays whole), each line indented by `indent` spaces and
    ended by a new line
    */
    private static void appendWrapped(StringBuilder out, String text, int indent)
    {
        int column = 0;
        int position = 0;
        final int length = text.length();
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
            final int wordLength = end - position;
            if ( column > 0 && column + 1 + wordLength > LINE_WIDTH ) {
                out.append('\n');
                column = 0;
            }
            if ( column == 0 ) {
                appendIndent(out, indent);
                column = indent;
            }
            else {
                out.append(' ');
                column++;
            }
            out.append(text, position, end);
            column += wordLength;
            position = end;
        }
        if ( column > 0 ) {
            out.append('\n');
        }
    }

    /**
    The names of the values, the optional ones between brackets
    (`MAP [SKILL]`), and `...` after the ones of an option that takes all the
    values that follow
    */
    private static String valueSynopsis(CommandLineOption option)
    {
        final String names = option.getValueNames();
        final int minimum = option.getMinimumValueCount();
        final String ending = option.isOpenEnded() ? "..." : "";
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
    private static String optionSynopsis(CommandLineOption option)
    {
        StringBuilder text = new StringBuilder();
        if ( option.getShortName() != '\0' ) {
            text.append('-');
            text.append(option.getShortName());
            text.append(", ");
        }
        if ( option.isNegatable() ) {
            text.append("--[no-]");
            text.append(option.getName());
        }
        else {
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
    private static String optionDescription(CommandLineOption option)
    {
        StringBuilder text = new StringBuilder();
        text.append(option.getDescription());
        if ( option.isRequired() ) {
            if ( text.length() > 0 ) {
                text.append(' ');
            }
            text.append("Required.");
            return text.toString();
        }
        StringBuilder defaultValue = new StringBuilder();
        if ( option.getValueCount() > 0 || option.isNegatable() ) {
            option.appendDefaultValue(defaultValue);
        }
        if ( defaultValue.length() > 0 ) {
            if ( text.length() > 0 ) {
                text.append(' ');
            }
            text.append("Default: ");
            text.append(defaultValue);
            text.append('.');
        }
        return text.toString();
    }

    /**
    ` (with --radiance-method galerkin)` for a group with a requirement
    */
    private static String groupCondition(CommandLineParser parser, int groupIndex)
    {
        final CommandLineOptionGroup group = parser.getGroup(groupIndex);
        if ( !group.hasRequirement() ) {
            return "";
        }
        final ChoiceOption selector = group.getRequirementSelector();
        final String value = selector.getChoiceName(group.getRequirementValue());
        return " (with " + selector.getSpelling() + " " + (value == null ? "" : value) + ")";
    }

    public static void appendHelp(CommandLineParser parser, StringBuilder out)
    {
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
            final CommandLineOptionGroup group = parser.getGroup(g);
            if ( group.getOptionCount() == 0 ) {
                continue;
            }
            out.append('\n');
            appendWrapped(out, group.getTitle() + groupCondition(parser, g) + ":", 0);
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                final CommandLineOption option = group.getOption(i);
                appendIndent(out, 2);
                out.append(optionSynopsis(option));
                out.append('\n');
                appendWrapped(out, optionDescription(option), 6);
                option.appendHelpDetails(out, "        ", false);
            }
        }
    }

    public static void appendMarkdown(CommandLineParser parser, StringBuilder out)
    {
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
            final CommandLineOptionGroup group = parser.getGroup(g);
            if ( group.getOptionCount() == 0 ) {
                continue;
            }
            out.append("\n### ");
            out.append(group.getTitle());
            out.append("\n\n");
            if ( group.hasRequirement() ) {
                final ChoiceOption selector = group.getRequirementSelector();
                final String value = selector.getChoiceName(group.getRequirementValue());
                out.append("Only with `");
                out.append(selector.getSpelling());
                out.append(' ');
                out.append(value == null ? "" : value);
                out.append("`.\n\n");
            }
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                final CommandLineOption option = group.getOption(i);
                out.append("- `");
                out.append(optionSynopsis(option));
                out.append("`: ");
                out.append(optionDescription(option));
                out.append('\n');
                StringBuilder details = new StringBuilder();
                option.appendHelpDetails(details, "  - ", true);
                out.append(details);
            }
        }
    }

    private static boolean needsQuotes(String text)
    {
        if ( text.isEmpty() ) {
            return true;
        }
        for ( int i = 0; i < text.length(); i++ ) {
            final char c = text.charAt(i);
            final boolean plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')
                || c == '-' || c == '_' || c == '.' || c == '/' || c == ',' || c == ':' || c == '+' || c == '='
                || c == '@' || c == '%';
            if ( !plain ) {
                return true;
            }
        }
        return false;
    }

    /**
    Appends `text` for a POSIX shell: as it is, or between single quotes
    */
    private static void appendQuoted(StringBuilder out, String text)
    {
        if ( !needsQuotes(text) ) {
            out.append(text);
            return;
        }
        out.append('\'');
        for ( int i = 0; i < text.length(); i++ ) {
            if ( text.charAt(i) == '\'' ) {
                out.append("'\\''");
            }
            else {
                out.append(text.charAt(i));
            }
        }
        out.append('\'');
    }

    /**
    Appends the option and the values of `text`, separated by spaces, in a
    line of their own
    */
    private static void appendOptionValues(StringBuilder out, CommandLineOption option, String text)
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

    /**
    The program name, then one line per option of the applicable groups
    that has a value, then the operands, joined by ` \` as a shell command
    line
    */
    public static void appendConfiguration(
        CommandLineParser parser,
        CommandLineParseResult result,
        StringBuilder out)
    {
        out.append(parser.getProgramName());
        boolean openEnded = false;
        // The first group holds --help and --print-configuration
        for ( int g = 1; g < parser.getGroupCount(); g++ ) {
            final CommandLineOptionGroup group = parser.getGroup(g);
            if ( !group.isApplicable() ) {
                continue;
            }
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                final CommandLineOption option = group.getOption(i);
                if ( !option.hasValue() ) {
                    continue;
                }
                if ( option.getValueCount() == 0 ) {
                    StringBuilder value = new StringBuilder();
                    option.appendCurrentValue(value);
                    // A flag: on, or off when it can be negated
                    final boolean on = value.toString().equals("on");
                    if ( !on && !option.isNegatable() ) {
                        continue;
                    }
                    out.append(" \\\n    ");
                    out.append(on ? option.getSpelling() : "--no-" + option.getName());
                    openEnded = false;
                    continue;
                }
                openEnded = option.isOpenEnded();
                if ( openEnded ) {
                    out.append(" \\\n    ");
                    out.append(option.getSpelling());
                    for ( int k = 0; k < option.getOccurrenceCount(); k++ ) {
                        StringBuilder text = new StringBuilder();
                        option.appendOccurrence(k, text);
                        out.append(' ');
                        appendQuoted(out, text.toString());
                    }
                    continue;
                }
                for ( int k = 0; k < option.getOccurrenceCount(); k++ ) {
                    StringBuilder text = new StringBuilder();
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
}
