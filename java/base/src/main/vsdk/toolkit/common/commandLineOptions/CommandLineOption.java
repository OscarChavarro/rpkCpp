package vsdk.toolkit.common.commandLineOptions;

/**
One command line option, which owns its value: the default given when it
is declared, and the value parsed from the command line when it is given
(`isGiven`). A program reads the values after the parse; nothing is written
anywhere while parsing.

The option is written `--name` (style of doc/commandLineOptions.md), and
optionally `-x` with a one letter short name. An option native to the
window system toolkit (`setToolkitNative`) is written with a single dash,
`-name`, as the X Toolkit options.

Subclasses give the value type: they parse the `getValueCount()` values
that follow the option, and write the default and current values as
command line text (for the help and for `--print-configuration`).
*/
public abstract class CommandLineOption
{
    private final String name;
    private char shortName;
    private final int valueCount;
    private int minimumValueCount;
    private String impliedValue;
    private final String valueNames;
    private final String description;
    private boolean given;
    private boolean present;
    private boolean toolkitNative;
    private boolean passedToToolkit;
    private boolean required;

    protected CommandLineOption(String name, int valueCount, String valueNames, String description)
    {
        this.name = name;
        this.shortName = '\0';
        this.valueCount = valueCount;
        this.minimumValueCount = valueCount;
        this.impliedValue = "";
        this.valueNames = valueNames == null ? "" : valueNames;
        this.description = description == null ? "" : description;
        this.given = false;
        this.present = false;
        this.toolkitNative = false;
        this.passedToToolkit = false;
        this.required = false;
    }

    /**
    Adds the error "option '--name': <problem>" to the diagnostics
    */
    protected void reportValueError(CommandLineDiagnostics diagnostics, String problem)
    {
        diagnostics.addError("option '" + getSpelling() + "': " + problem);
    }

    /**
    Marks the option as given (for a value set without `parse`, as the
    negation of a flag)
    */
    protected void markGiven()
    {
        given = true;
        present = true;
    }

    public String getName()
    {
        return name;
    }

    public char getShortName()
    {
        return shortName;
    }

    public void setShortName(char letter)
    {
        shortName = letter;
    }

    public int getValueCount()
    {
        return valueCount;
    }

    /**
    The number of values that must follow the option: `getValueCount()`,
    unless `setOptionalValues` makes the last ones optional
    */
    public int getMinimumValueCount()
    {
        return minimumValueCount;
    }

    /**
    Makes optional the values after the first `minimumCount` ones. They end
    at the next option, and `implied` is the text that takes the place of
    each one that is not given (`--turbo` as `--turbo 200`).
    */
    public void setOptionalValues(int minimumCount, String implied)
    {
        minimumValueCount = minimumCount;
        impliedValue = implied;
    }

    /**
    Whether the option goes on taking values up to the next option, each one
    as if the option were written again before it
    */
    public boolean isOpenEnded()
    {
        return false;
    }

    public String getValueNames()
    {
        return valueNames;
    }

    public String getDescription()
    {
        return description;
    }

    /**
    The option as written on the command line: `--name` or, for a toolkit
    native option, `-name`
    */
    public String getSpelling()
    {
        if ( toolkitNative ) {
            return "-" + name;
        }
        return "--" + name;
    }

    public boolean isToolkitNative()
    {
        return toolkitNative;
    }

    /**
    Makes the option native to the window system toolkit: written with a
    single dash. When `passToToolkit` is true, the parser also keeps the
    option and its values in the arguments it hands to the toolkit, which
    reads them itself (Xt, GLUT).
    */
    public void setToolkitNative(boolean passToToolkit)
    {
        toolkitNative = true;
        passedToToolkit = passToToolkit;
    }

    public boolean isPassedToToolkit()
    {
        return passedToToolkit;
    }

    public void setPassedToToolkit(boolean passToToolkit)
    {
        passedToToolkit = passToToolkit;
    }

    public boolean isGiven()
    {
        return given;
    }

    /**
    Whether the option appeared on the command line, its values valid or
    not (a required option given with a bad value is not reported missing)
    */
    public boolean isPresent()
    {
        return present;
    }

    /**
    A required option must be given: the parser reports it as missing
    otherwise (unless its group does not apply), and the help writes
    "Required." in place of a default value
    */
    public void setRequired()
    {
        required = true;
    }

    public boolean isRequired()
    {
        return required;
    }

    /**
    Called by the parser with the values that follow the option; the optional
    ones that are missing get their implied text. On success the option
    becomes given.
    @return false, with an error in the diagnostics, when the values do
    not fit the option
    */
    public boolean parse(String[] values, int count, CommandLineDiagnostics diagnostics)
    {
        present = true;
        if ( count < minimumValueCount || count > valueCount ) {
            reportValueError(diagnostics, "needs " + valueCount + " value" + (valueCount == 1 ? "" : "s")
                + " (" + valueNames + ")");
            return false;
        }
        String[] complete = values;
        if ( count < valueCount ) {
            complete = new String[valueCount];
            for ( int i = 0; i < valueCount; i++ ) {
                complete[i] = i < count ? values[i] : impliedValue;
            }
        }
        if ( !parseValues(complete, diagnostics) ) {
            return false;
        }
        given = true;
        return true;
    }

    /**
    A flag that can be negated answers to `--no-<name>` too
    */
    public boolean isNegatable()
    {
        return false;
    }

    /**
    Called by the parser for `--no-<name>`; only negatable flags take it
    */
    public void negate()
    {
    }

    /**
    @return true when the option has a value (given, or a default); an
    option without value is left out of `--print-configuration`
    */
    public boolean hasValue()
    {
        return true;
    }

    /**
    Appends the default value as command line text; nothing when there is
    no default
    */
    public abstract void appendDefaultValue(StringBuilder out);

    /**
    Appends the current value as command line text (values separated by
    spaces)
    */
    public abstract void appendCurrentValue(StringBuilder out);

    /**
    How many times `--print-configuration` writes the option: once, except
    for an option that keeps the value of each time it is given
    */
    public int getOccurrenceCount()
    {
        return 1;
    }

    /**
    Appends the value of one of the times that `--print-configuration`
    writes the option, from 0 to `getOccurrenceCount() - 1`
    */
    public void appendOccurrence(int index, StringBuilder out)
    {
        appendCurrentValue(out);
    }

    /**
    Appends the lines that the help writes after the description (the
    choices of a choice option, a range); each line starts with `indent`
    and ends with a new line. With `markdown`, names are written as code.
    */
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
    }

    /**
    Checks the declaration (a default value inside its range).
    @return an empty text when it is right, or the problem
    */
    public String checkDeclaration()
    {
        return "";
    }

    /**
    Parses exactly `getValueCount()` values (`parse` checks the count)
    */
    protected abstract boolean parseValues(String[] values, CommandLineDiagnostics diagnostics);
}
