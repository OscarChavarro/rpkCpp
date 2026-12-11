package vsdk.toolkit.common.commandLineOptions;

/**
A real number option, with an optional inclusive range or minimum
*/
public class DoubleOption extends CommandLineOption
{
    private final double defaultValue;
    private double value;
    private boolean ranged;
    private double minimum;
    private double maximum;
    private boolean bounded;

    public DoubleOption(String name, String valueName, String description, double defaultValue)
    {
        super(name, 1, valueName, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.ranged = false;
        this.minimum = 0.0;
        this.maximum = 0.0;
        this.bounded = false;
    }

    /**
    Values outside [minimum, maximum] are errors
    */
    public void setRange(double minimumValue, double maximumValue)
    {
        ranged = true;
        bounded = true;
        minimum = minimumValue;
        maximum = maximumValue;
    }

    /**
    Values below the minimum are errors (no maximum)
    */
    public void setMinimum(double minimumValue)
    {
        ranged = true;
        bounded = false;
        minimum = minimumValue;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        double[] parsed = new double[1];
        if ( !CommandLineValueParser.parseDouble(values[0], parsed) ) {
            reportValueError(diagnostics, "'" + values[0] + "' is not a number");
            return false;
        }
        if ( ranged && (parsed[0] < minimum || (bounded && parsed[0] > maximum)) ) {
            if ( !bounded ) {
                reportValueError(diagnostics, values[0] + " is less than " + Double.toString(minimum));
                return false;
            }
            reportValueError(diagnostics, values[0] + " is outside [" + Double.toString(minimum) + ", "
                + Double.toString(maximum) + "]");
            return false;
        }
        value = parsed[0];
        return true;
    }

    public double getValue()
    {
        return value;
    }

    public double getDefaultValue()
    {
        return defaultValue;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        out.append(Double.toString(defaultValue));
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(Double.toString(value));
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        if ( ranged ) {
            out.append(indent);
            if ( !bounded ) {
                out.append("Minimum: ");
                out.append(Double.toString(minimum));
                out.append(".\n");
                return;
            }
            out.append("Range: ");
            out.append(Double.toString(minimum));
            out.append(" to ");
            out.append(Double.toString(maximum));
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
