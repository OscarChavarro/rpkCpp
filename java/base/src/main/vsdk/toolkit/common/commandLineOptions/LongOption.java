package vsdk.toolkit.common.commandLineOptions;

/**
A long integer option, with an optional inclusive range or minimum
*/
public class LongOption extends CommandLineOption
{
    private final long defaultValue;
    private long value;
    private boolean ranged;
    private long minimum;
    private long maximum;
    private boolean bounded;

    public LongOption(String name, String valueName, String description, long defaultValue)
    {
        super(name, 1, valueName, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.ranged = false;
        this.minimum = 0L;
        this.maximum = 0L;
        this.bounded = false;
    }

    /**
    Values outside [minimum, maximum] are errors
    */
    public void setRange(long minimumValue, long maximumValue)
    {
        ranged = true;
        bounded = true;
        minimum = minimumValue;
        maximum = maximumValue;
    }

    /**
    Values below the minimum are errors (no maximum)
    */
    public void setMinimum(long minimumValue)
    {
        ranged = true;
        bounded = false;
        minimum = minimumValue;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        long[] parsed = new long[1];
        if ( !CommandLineValueParser.parseLong(values[0], parsed) ) {
            reportValueError(diagnostics, "'" + values[0] + "' is not an integer");
            return false;
        }
        if ( ranged && (parsed[0] < minimum || (bounded && parsed[0] > maximum)) ) {
            if ( !bounded ) {
                reportValueError(diagnostics, values[0] + " is less than " + minimum);
                return false;
            }
            reportValueError(diagnostics, values[0] + " is outside [" + minimum + ", " + maximum + "]");
            return false;
        }
        value = parsed[0];
        return true;
    }

    public long getValue()
    {
        return value;
    }

    public long getDefaultValue()
    {
        return defaultValue;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        out.append(defaultValue);
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(value);
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        if ( ranged ) {
            out.append(indent);
            if ( !bounded ) {
                out.append("Minimum: ");
                out.append(minimum);
                out.append(".\n");
                return;
            }
            out.append("Range: ");
            out.append(minimum);
            out.append(" to ");
            out.append(maximum);
            out.append(".\n");
        }
    }

    @Override
    public String checkDeclaration()
    {
        if ( ranged && (defaultValue < minimum || (bounded && defaultValue > maximum)) ) {
            return "default value outside its range";
        }
        return "";
    }
}
