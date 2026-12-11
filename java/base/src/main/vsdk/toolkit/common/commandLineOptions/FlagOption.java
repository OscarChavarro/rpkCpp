package vsdk.toolkit.common.commandLineOptions;

/**
A boolean option, written without a value: `--name` sets it to true. A
negatable flag also answers to `--no-name`, which sets it to false.
*/
public class FlagOption extends CommandLineOption
{
    private final boolean defaultValue;
    private boolean value;
    private final boolean negatable;

    public FlagOption(String name, String description, boolean defaultValue, boolean negatable)
    {
        super(name, 0, "", description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.negatable = negatable;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        value = true;
        return true;
    }

    public boolean getValue()
    {
        return value;
    }

    public boolean getDefaultValue()
    {
        return defaultValue;
    }

    @Override
    public boolean isNegatable()
    {
        return negatable;
    }

    @Override
    public void negate()
    {
        value = false;
        markGiven();
    }

    /**
    A flag has no value text: the help says whether it is on by default
    */
    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        out.append(defaultValue ? "on" : "off");
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(value ? "on" : "off");
    }
}
