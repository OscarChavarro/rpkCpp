package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.logging.Logger;

/**
Registry of the option groups of a program, and the parse of its command
line (style of doc/commandLineOptions.md): one pass over the arguments,
exact names, values by count, `--` ending the options. The groups are not
copied: they must live as long as the parser.
*/
public class CommandLineParser
{
    public enum UnknownOptionPolicy {
        /// An unknown option is an error
        REJECT_UNKNOWN_OPTIONS,
        /// Unknown options are kept for a window system toolkit (and, when the
        /// program takes no operands, the other arguments too, as they may be
        /// values of the toolkit's options)
        KEEP_UNKNOWN_OPTIONS,
        /// An unknown option is a warning, and the program goes on without it
        WARN_ABOUT_UNKNOWN_OPTIONS
    }

    public enum RepetitionPolicy {
        /// The last time that an option is given wins
        LAST_OCCURRENCE_WINS,
        /// The first time that an option is given wins, and the others are
        /// ignored, with a warning for the ones that have a value
        FIRST_OCCURRENCE_WINS
    }

    /// Maximum number of operands without limit
    private static final int UNLIMITED_OPERANDS = -1;
    /// Largest number of values an option may take
    private static final int MAXIMUM_VALUE_COUNT = 8;
    private static final int EXIT_CODE_SUCCESS = 0;
    private static final int EXIT_CODE_USAGE_ERROR = 2;

    private final String programName;
    private final String operandsUsage;
    private String description;
    private final CommandLineStandardOptions standardOptions;
    private final ArrayList<CommandLineOptionGroup> groups;
    private int minimumOperands;
    private int maximumOperands;
    private UnknownOptionPolicy unknownOptionPolicy;
    private RepetitionPolicy repetitionPolicy;
    private boolean caseInsensitiveNames;
    private boolean systemPropertiesEnabled;

    /**
    @param programName the name the help and the messages use
    @param operandsUsage the operands in the usage line, as
    `[options] SCENE.mgf`
    */
    public CommandLineParser(String programName, String operandsUsage)
    {
        this.programName = programName;
        this.operandsUsage = operandsUsage == null ? "" : operandsUsage;
        this.description = "";
        this.standardOptions = new CommandLineStandardOptions();
        this.groups = new ArrayList<CommandLineOptionGroup>();
        this.minimumOperands = 0;
        this.maximumOperands = 0;
        this.unknownOptionPolicy = UnknownOptionPolicy.REJECT_UNKNOWN_OPTIONS;
        this.repetitionPolicy = RepetitionPolicy.LAST_OCCURRENCE_WINS;
        this.caseInsensitiveNames = false;
        this.systemPropertiesEnabled = false;
        groups.add(standardOptions);
    }

    /**
    @return the maximum number of operands of `setOperandCount` that means
    no limit
    */
    public static int getUnlimitedOperands()
    {
        return UNLIMITED_OPERANDS;
    }

    /**
    @return the largest number of values an option may take
    */
    public static int getMaximumValueCount()
    {
        return MAXIMUM_VALUE_COUNT;
    }

    /**
    @return the exit code of a program that printed its help or its
    configuration
    */
    public static int getExitCodeSuccess()
    {
        return EXIT_CODE_SUCCESS;
    }

    /**
    @return the exit code of a program whose command line has errors
    */
    public static int getExitCodeUsageError()
    {
        return EXIT_CODE_USAGE_ERROR;
    }

    /**
    A paragraph that the help writes below the usage line
    */
    public void setDescription(String text)
    {
        description = text;
    }

    /**
    The number of operands the program takes, `maximum` may be
    `getUnlimitedOperands()` (by default the program takes none)
    */
    public void setOperandCount(int minimum, int maximum)
    {
        minimumOperands = minimum;
        maximumOperands = maximum;
    }

    public void setUnknownOptionPolicy(UnknownOptionPolicy policy)
    {
        unknownOptionPolicy = policy;
    }

    /**
    What happens with an option given several times (by default, the last
    one wins)
    */
    public void setRepetitionPolicy(RepetitionPolicy policy)
    {
        repetitionPolicy = policy;
    }

    /**
    Takes the names of the options in upper or lower case, as `-WIDTH` for
    `-width`; one letter names stay exact. Called before `addGroup`.
    */
    public void enableCaseInsensitiveNames()
    {
        caseInsensitiveNames = true;
    }

    public void enablePrintConfiguration()
    {
        standardOptions.enablePrintConfiguration();
    }

    /**
    Takes `-Dkey=value` arguments as Java system properties
    (`System.setProperty`)
    */
    public void enableSystemProperties()
    {
        systemPropertiesEnabled = true;
    }

    public String getProgramName()
    {
        return programName;
    }

    public String getOperandsUsage()
    {
        return operandsUsage;
    }

    public String getDescription()
    {
        return description;
    }

    /**
    The groups, the standard options (`--help`) first
    */
    public int getGroupCount()
    {
        return groups.size();
    }

    public CommandLineOptionGroup getGroup(int index)
    {
        return groups.get(index);
    }

    private boolean haveSameName(String a, String b)
    {
        return caseInsensitiveNames ? a.equalsIgnoreCase(b) : a.equals(b);
    }

    /**
    Whether two options are written the same way: the same name, the same
    letter, or the letter of one and the one letter name of the other
    */
    private boolean clash(CommandLineOption a, CommandLineOption b)
    {
        if ( haveSameName(a.getSpelling(), b.getSpelling()) ) {
            return true;
        }
        if ( a.getShortName() != '\0' && (a.getShortName() == b.getShortName()
             || b.getSpelling().equals("-" + a.getShortName())) ) {
            return true;
        }
        return b.getShortName() != '\0' && a.getSpelling().equals("-" + b.getShortName());
    }

    private CommandLineOption findLongOption(String name)
    {
        for ( CommandLineOptionGroup group : groups ) {
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                CommandLineOption option = group.getOption(i);
                if ( !option.isToolkitNative() && haveSameName(option.getName(), name) ) {
                    return option;
                }
            }
        }
        return null;
    }

    private CommandLineOption findNativeOption(String name)
    {
        for ( CommandLineOptionGroup group : groups ) {
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                CommandLineOption option = group.getOption(i);
                if ( option.isToolkitNative() && haveSameName(option.getName(), name) ) {
                    return option;
                }
            }
        }
        return null;
    }

    private CommandLineOption findShortOption(char letter)
    {
        for ( CommandLineOptionGroup group : groups ) {
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                CommandLineOption option = group.getOption(i);
                if ( option.getShortName() != '\0' && option.getShortName() == letter ) {
                    return option;
                }
            }
        }
        return null;
    }

    /**
    The option of an argument with a single dash: a letter (`-o`), or the
    name of a native option (`-geometry`, `-2`)
    */
    private CommandLineOption findSingleDashOption(String argument)
    {
        final CommandLineOption option = argument.length() == 2 ? findShortOption(argument.charAt(1)) : null;
        return option != null ? option : findNativeOption(argument.substring(1));
    }

    private void checkOptionDeclaration(CommandLineOption option)
    {
        final String problem = option.checkDeclaration();
        if ( !problem.isEmpty() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                "option '" + option.getSpelling() + "': " + problem);
        }
        if ( option.getValueCount() > MAXIMUM_VALUE_COUNT ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                "option '" + option.getSpelling() + "' takes too many values");
        }
        if ( option.getMinimumValueCount() < 0 || option.getMinimumValueCount() > option.getValueCount() ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                "option '" + option.getSpelling() + "' has a wrong number of optional values");
        }
        boolean duplicated = false;
        for ( CommandLineOptionGroup group : groups ) {
            for ( int i = 0; i < group.getOptionCount() && !duplicated; i++ ) {
                duplicated = clash(option, group.getOption(i));
            }
        }
        if ( duplicated ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                "option '" + option.getSpelling() + "' declared twice");
        }
    }

    /**
    Registers a group (not owned). Two options with the same name, or a
    declaration that is wrong (`CommandLineOption.checkDeclaration`), are
    programming errors, reported through `Logger` as fatal errors.
    */
    public void addGroup(CommandLineOptionGroup group)
    {
        for ( CommandLineOptionGroup registered : groups ) {
            if ( registered == group ) {
                Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                    "group '" + group.getName() + "' registered twice");
                return;
            }
        }
        for ( int i = 0; i < group.getOptionCount(); i++ ) {
            checkOptionDeclaration(group.getOption(i));
            // Two options of the same group with the same name
            for ( int j = 0; j < i; j++ ) {
                final CommandLineOption a = group.getOption(i);
                final CommandLineOption b = group.getOption(j);
                if ( clash(a, b) ) {
                    Logger.reportMessage(this, Logger.FATAL_ERROR, "addGroup",
                        "option '" + a.getSpelling() + "' declared twice");
                }
            }
        }
        groups.add(group);
    }

    /**
    Levenshtein distance between two texts
    */
    private static int editDistance(String a, String b)
    {
        final int n = a.length();
        final int m = b.length();
        int[] previous = new int[m + 1];
        int[] current = new int[m + 1];
        for ( int j = 0; j <= m; j++ ) {
            previous[j] = j;
        }
        for ( int i = 1; i <= n; i++ ) {
            current[0] = i;
            for ( int j = 1; j <= m; j++ ) {
                final int substitution = previous[j - 1] + (a.charAt(i - 1) == b.charAt(j - 1) ? 0 : 1);
                final int deletion = previous[j] + 1;
                final int insertion = current[j - 1] + 1;
                int best = substitution < deletion ? substitution : deletion;
                if ( insertion < best ) {
                    best = insertion;
                }
                current[j] = best;
            }
            int[] swap = previous;
            previous = current;
            current = swap;
        }
        return previous[m];
    }

    /**
    @return the spelling of the registered option nearest to `spelling`, or an
    empty text when none is near enough to be a likely typing error
    */
    private String nearestSpelling(String spelling)
    {
        String best = "";
        int bestDistance = spelling.length() / 3;
        if ( bestDistance < 2 ) {
            bestDistance = 2;
        }
        bestDistance++;
        for ( CommandLineOptionGroup group : groups ) {
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                final String candidate = group.getOption(i).getSpelling();
                final int distance = editDistance(spelling, candidate);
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
    private static boolean looksLikeNumber(String text)
    {
        if ( text.length() < 2 || text.charAt(0) != '-' ) {
            return false;
        }
        final char c = text.charAt(1);
        return (c >= '0' && c <= '9') || c == '.';
    }

    /**
    Whether the argument is an option, known or not, and not a value: a dash
    and a name, and not a number, unless a native option has that name (`-2`)
    */
    private boolean looksLikeOption(String argument)
    {
        if ( argument.length() < 2 || argument.charAt(0) != '-' ) {
            return false;
        }
        return !looksLikeNumber(argument) || findSingleDashOption(argument) != null;
    }

    private void keepOrReject(String argument, int argumentIndex, CommandLineParseResult result)
    {
        if ( unknownOptionPolicy == UnknownOptionPolicy.KEEP_UNKNOWN_OPTIONS ) {
            result.addKeptArgument(argument, argumentIndex);
            return;
        }
        String name = argument;
        final int equals = argument.indexOf('=');
        if ( equals > 0 ) {
            name = argument.substring(0, equals);
        }
        String message = "unknown option '" + name + "'";
        final String suggestion = nearestSpelling(name);
        if ( !suggestion.isEmpty() ) {
            message = message + "; did you mean '" + suggestion + "'?";
        }
        if ( unknownOptionPolicy == UnknownOptionPolicy.WARN_ABOUT_UNKNOWN_OPTIONS ) {
            result.getDiagnostics().addWarning(message);
        }
        else {
            result.getDiagnostics().addError(message);
        }
    }

    private void addOperand(String argument, int argumentIndex, CommandLineParseResult result)
    {
        if ( unknownOptionPolicy == UnknownOptionPolicy.KEEP_UNKNOWN_OPTIONS && maximumOperands == 0 ) {
            result.addKeptArgument(argument, argumentIndex);
            return;
        }
        result.addOperand(argument);
    }

    /**
    Adds the option to the ones `taken` in this parse.
    @return true when it was there and only the first time counts
    */
    private boolean isIgnoredRepetition(
        CommandLineOption option,
        ArrayList<CommandLineOption> taken,
        CommandLineParseResult result)
    {
        if ( repetitionPolicy != RepetitionPolicy.FIRST_OCCURRENCE_WINS ) {
            return false;
        }
        if ( taken.contains(option) ) {
            if ( option.getValueCount() > 0 || option.isNegatable() ) {
                result.getDiagnostics().addWarning("option '" + option.getSpelling()
                    + "' is given several times: only the first one counts");
            }
            return true;
        }
        taken.add(option);
        return false;
    }

    /**
    Gives the option the values that follow it at `position`: the ones it
    needs, and the optional ones up to the next option.
    @return the number of arguments taken
    */
    private int takeValues(
        CommandLineOption option,
        ArrayList<String> arguments,
        ArrayList<Integer> argumentIndices,
        int position,
        ArrayList<CommandLineOption> taken,
        CommandLineParseResult result)
    {
        final int minimum = option.getMinimumValueCount();
        final String spelling = arguments.get(position);
        if ( position + minimum >= arguments.size() ) {
            result.getDiagnostics().addError("option '" + spelling + "' needs "
                + (minimum < option.getValueCount() ? "at least " : "") + minimum + " value"
                + (minimum == 1 ? "" : "s") + " (" + option.getValueNames() + ")");
            return arguments.size() - position - 1;
        }
        int count = minimum;
        while ( count < option.getValueCount() && position + count + 1 < arguments.size()
                && !looksLikeOption(arguments.get(position + count + 1)) ) {
            count++;
        }
        final boolean ignored = isIgnoredRepetition(option, taken, result);
        if ( !ignored ) {
            String[] values = new String[count];
            for ( int k = 0; k < count; k++ ) {
                values[k] = arguments.get(position + 1 + k);
            }
            option.parse(values, count, result.getDiagnostics());
        }
        while ( option.isOpenEnded() && position + count + 1 < arguments.size()
                && !looksLikeOption(arguments.get(position + count + 1)) ) {
            count++;
            if ( !ignored ) {
                option.parse(new String[] {arguments.get(position + count)}, 1, result.getDiagnostics());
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
    private void takeAttachedValues(CommandLineOption option, String text, CommandLineParseResult result)
    {
        final int count = option.getValueCount();
        if ( count == 0 ) {
            result.getDiagnostics().addError("option '" + option.getSpelling() + "' takes no value");
            return;
        }
        String[] values = new String[MAXIMUM_VALUE_COUNT];
        int[] found = {1};
        if ( count == 1 ) {
            values[0] = text;
        }
        else {
            CommandLineValueParser.splitAtCommas(text, values, MAXIMUM_VALUE_COUNT, found);
        }
        if ( found[0] < option.getMinimumValueCount() || found[0] > count ) {
            result.getDiagnostics().addError("option '" + option.getSpelling() + "' needs " + count
                + " values separated by commas (" + option.getValueNames() + ")");
            return;
        }
        String[] given = new String[found[0]];
        System.arraycopy(values, 0, given, 0, found[0]);
        option.parse(given, found[0], result.getDiagnostics());
    }

    private void parseArguments(
        ArrayList<String> arguments,
        ArrayList<Integer> argumentIndices,
        CommandLineParseResult result)
    {
        boolean optionsEnded = false;
        ArrayList<CommandLineOption> taken = new ArrayList<CommandLineOption>();
        for ( int i = 0; i < arguments.size(); i++ ) {
            final String argument = arguments.get(i);
            final int argumentIndex = argumentIndices.get(i);
            if ( optionsEnded ) {
                addOperand(argument, argumentIndex, result);
                continue;
            }
            if ( argument.equals("--") ) {
                optionsEnded = true;
                continue;
            }
            if ( argument.startsWith("--") ) {
                final String body = argument.substring(2);
                final int equals = body.indexOf('=');
                final String name = equals < 0 ? body : body.substring(0, equals);
                CommandLineOption option = findLongOption(name);
                if ( option == null && name.length() > 3 && haveSameName(name.substring(0, 3), "no-") ) {
                    CommandLineOption negatable = findLongOption(name.substring(3));
                    if ( negatable != null && negatable.isNegatable() ) {
                        if ( equals >= 0 ) {
                            result.getDiagnostics().addError("option '--" + name + "' takes no value");
                        }
                        else if ( !isIgnoredRepetition(negatable, taken, result) ) {
                            negatable.negate();
                        }
                        continue;
                    }
                }
                if ( option == null ) {
                    keepOrReject(argument, argumentIndex, result);
                    continue;
                }
                if ( equals >= 0 ) {
                    if ( !isIgnoredRepetition(option, taken, result) ) {
                        takeAttachedValues(option, body.substring(equals + 1), result);
                    }
                }
                else if ( option.getValueCount() == 0 ) {
                    if ( !isIgnoredRepetition(option, taken, result) ) {
                        option.parse(new String[0], 0, result.getDiagnostics());
                    }
                }
                else {
                    i += takeValues(option, arguments, argumentIndices, i, taken, result);
                }
                continue;
            }
            if ( looksLikeOption(argument) ) {
                if ( systemPropertiesEnabled && argument.startsWith("-D") && argument.length() > 2 ) {
                    final String definition = argument.substring(2);
                    final int equals = definition.indexOf('=');
                    if ( equals < 0 ) {
                        System.setProperty(definition, "true");
                    }
                    else {
                        System.setProperty(definition.substring(0, equals), definition.substring(equals + 1));
                    }
                    continue;
                }
                CommandLineOption option = findSingleDashOption(argument);
                if ( option == null ) {
                    keepOrReject(argument, argumentIndex, result);
                    continue;
                }
                if ( option.getValueCount() == 0 ) {
                    if ( !isIgnoredRepetition(option, taken, result) ) {
                        option.parse(new String[0], 0, result.getDiagnostics());
                    }
                    if ( option.isPassedToToolkit() ) {
                        result.addKeptArgument(argument, argumentIndex);
                    }
                }
                else {
                    i += takeValues(option, arguments, argumentIndices, i, taken, result);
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
    private void checkRequirements(CommandLineParseResult result)
    {
        for ( CommandLineOptionGroup group : groups ) {
            if ( group.isApplicable() ) {
                for ( int i = 0; i < group.getOptionCount(); i++ ) {
                    final CommandLineOption option = group.getOption(i);
                    if ( option.isRequired() && !option.isPresent() ) {
                        result.getDiagnostics().addError("missing required option '"
                            + option.getSpelling() + "'");
                    }
                }
                continue;
            }
            final ChoiceOption selector = group.getRequirementSelector();
            final String required = selector.getChoiceName(group.getRequirementValue());
            for ( int i = 0; i < group.getOptionCount(); i++ ) {
                final CommandLineOption option = group.getOption(i);
                if ( option.isGiven() ) {
                    result.getDiagnostics().addWarning("option '" + option.getSpelling()
                        + "' has no effect: it applies only with " + selector.getSpelling() + " "
                        + (required == null ? "" : required));
                }
            }
        }
    }

    private CommandLineParseResult parseList(ArrayList<String> arguments, ArrayList<Integer> argumentIndices)
    {
        CommandLineParseResult result = new CommandLineParseResult();
        parseArguments(arguments, argumentIndices, result);

        if ( result.getOperandCount() < minimumOperands ) {
            result.getDiagnostics().addError("missing operand (usage: " + programName + " "
                + operandsUsage + ")");
        }
        else if ( maximumOperands != UNLIMITED_OPERANDS && result.getOperandCount() > maximumOperands ) {
            result.getDiagnostics().addError("unexpected operand '"
                + result.getOperand(maximumOperands) + "'");
        }
        checkRequirements(result);

        if ( standardOptions.isHelpRequested() ) {
            result.setStatus(CommandLineParseResult.ParseStatus.HELP_REQUESTED);
        }
        else if ( result.getDiagnostics().hasErrors() ) {
            result.setStatus(CommandLineParseResult.ParseStatus.ERROR_FOUND);
        }
        else if ( standardOptions.isConfigurationRequested() ) {
            result.setStatus(CommandLineParseResult.ParseStatus.CONFIGURATION_REQUESTED);
        }
        else {
            result.setStatus(CommandLineParseResult.ParseStatus.OK);
        }
        return result;
    }

    /**
    Parses a list of arguments that does not hold the program name
    */
    public CommandLineParseResult parse(List<String> arguments)
    {
        ArrayList<String> list = new ArrayList<String>();
        ArrayList<Integer> indices = new ArrayList<Integer>();
        for ( String argument : arguments ) {
            list.add(argument);
            indices.add(-1);
        }
        return parseList(list, indices);
    }

    /**
    Parses the arguments of a Java `main` (they do not hold the program
    name)
    */
    public CommandLineParseResult parse(String[] arguments)
    {
        ArrayList<String> list = new ArrayList<String>();
        ArrayList<Integer> indices = new ArrayList<Integer>();
        for ( int i = 0; i < arguments.length; i++ ) {
            if ( arguments[i] != null ) {
                list.add(arguments[i]);
                indices.add(-1);
            }
        }
        return parseList(list, indices);
    }

    /**
    Parses `argv[1]` to `argv[argc - 1]` (`argv[0]` is the program), as the
    C++ `parse(argc, argv)`
    */
    public CommandLineParseResult parse(int argc, String[] argv)
    {
        ArrayList<String> list = new ArrayList<String>();
        ArrayList<Integer> indices = new ArrayList<Integer>();
        for ( int i = 1; i < argc; i++ ) {
            if ( argv[i] != null ) {
                list.add(argv[i]);
                indices.add(i);
            }
        }
        return parseList(list, indices);
    }

    /**
    Prints what the result asks for: the help or the configuration to the
    standard output (exit code 0), or the errors and a hint to standard
    error (exit code 2); the warnings otherwise.
    @param exitCode a one element array that gets the exit code
    @return true when the program must exit now with `exitCode[0]`
    */
    public static boolean reportOutcome(CommandLineParser parser, CommandLineParseResult result, int[] exitCode)
    {
        final CommandLineDiagnostics diagnostics = result.getDiagnostics();
        StringBuilder text = new StringBuilder();
        switch ( result.getStatus() ) {
          case HELP_REQUESTED:
            CommandLineHelpFormatter.appendHelp(parser, text);
            System.out.print(text);
            System.out.flush();
            exitCode[0] = EXIT_CODE_SUCCESS;
            return true;
          case CONFIGURATION_REQUESTED:
            CommandLineHelpFormatter.appendConfiguration(parser, result, text);
            System.out.print(text);
            System.out.flush();
            exitCode[0] = EXIT_CODE_SUCCESS;
            return true;
          default:
            break;
        }
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            System.err.print(parser.getProgramName() + ": " + (diagnostics.isError(i) ? "error" : "warning")
                + ": " + diagnostics.getMessage(i) + "\n");
        }
        if ( result.getStatus() == CommandLineParseResult.ParseStatus.ERROR_FOUND ) {
            System.err.print("Try '" + parser.getProgramName() + " --help'.\n");
            System.err.flush();
            exitCode[0] = EXIT_CODE_USAGE_ERROR;
            return true;
        }
        System.err.flush();
        exitCode[0] = EXIT_CODE_SUCCESS;
        return false;
    }
}
