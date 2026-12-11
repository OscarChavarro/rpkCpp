package vsdk.toolkit.common.commandLineOptions;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
Three real numbers, with an optional range for every component
*/
public class Vector3DdOption extends CommandLineOption
{
    private final Vector3Dd defaultValue;
    private Vector3Dd value;
    private boolean ranged;
    private double minimum;
    private double maximum;

    public Vector3DdOption(String name, String valueNames, String description, Vector3Dd defaultValue)
    {
        super(name, 3, valueNames, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.ranged = false;
        this.minimum = 0.0;
        this.maximum = 0.0;
    }

    /**
    Components outside [minimum, maximum] are errors
    */
    public void setRange(double minimumValue, double maximumValue)
    {
        ranged = true;
        minimum = minimumValue;
        maximum = maximumValue;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        double[] components = new double[3];
        final int wrong = CommandLineValueParser.parseDoubles(values, 3, components);
        if ( wrong >= 0 ) {
            reportValueError(diagnostics, "'" + values[wrong] + "' is not a number");
            return false;
        }
        for ( int i = 0; ranged && i < 3; i++ ) {
            if ( components[i] < minimum || components[i] > maximum ) {
                reportValueError(diagnostics, values[i] + " is outside [" + Double.toString(minimum) + ", "
                    + Double.toString(maximum) + "]");
                return false;
            }
        }
        value = new Vector3Dd(components[0], components[1], components[2]);
        return true;
    }

    public Vector3Dd getValue()
    {
        return value;
    }

    public Vector3Dd getDefaultValue()
    {
        return defaultValue;
    }

    private static void appendValue(StringBuilder out, Vector3Dd vector)
    {
        final double[] components = {vector.x(), vector.y(), vector.z()};
        for ( int i = 0; i < 3; i++ ) {
            if ( i > 0 ) {
                out.append(' ');
            }
            out.append(Double.toString(components[i]));
        }
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        appendValue(out, defaultValue);
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        appendValue(out, value);
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        if ( ranged ) {
            out.append(indent);
            out.append("Range of each value: ");
            out.append(Double.toString(minimum));
            out.append(" to ");
            out.append(Double.toString(maximum));
            out.append(".\n");
        }
    }

    @Override
    public String checkDeclaration()
    {
        final double[] components = {defaultValue.x(), defaultValue.y(), defaultValue.z()};
        for ( int i = 0; ranged && i < 3; i++ ) {
            if ( components[i] < minimum || components[i] > maximum ) {
                return "default value outside its range";
            }
        }
        return "";
    }
}
