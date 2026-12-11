package vsdk.toolkit.common.commandLineOptions;

/**
A text option. Declared with a null default, it has a value only when
given.
*/
public class StringOption extends CommandLineOption
{
    private final boolean withDefault;
    private final String defaultValue;
    private String value;

    public StringOption(String name, String valueName, String description, String defaultValue)
    {
        super(name, 1, valueName, description);
        this.withDefault = defaultValue != null;
        this.defaultValue = defaultValue == null ? "" : defaultValue;
        this.value = this.defaultValue;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        value = values[0];
        return true;
    }

    public String getValue()
    {
        return value;
    }

    public boolean hasDefaultValue()
    {
        return withDefault;
    }

    @Override
    public boolean hasValue()
    {
        return withDefault || isGiven();
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        if ( withDefault ) {
            out.append(defaultValue);
        }
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(value);
    }
}
