package vsdk.toolkit.common.commandLineOptions;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/**
Two real numbers, with an optional range for every component
*/
public class Vector2DdOption extends CommandLineOption
{
    private final Vector2Dd defaultValue;
    private Vector2Dd value;
    private boolean ranged;
    private double minimum;
    private double maximum;

    public Vector2DdOption(String name, String valueNames, String description, Vector2Dd defaultValue)
    {
        super(name, 2, valueNames, description);
        this.defaultValue = new Vector2Dd(defaultValue);
        this.value = new Vector2Dd(defaultValue);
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
        double[] components = new double[2];
        final int wrong = CommandLineValueParser.parseDoubles(values, 2, components);
        if ( wrong >= 0 ) {
            reportValueError(diagnostics, "'" + values[wrong] + "' is not a number");
            return false;
        }
        for ( int i = 0; ranged && i < 2; i++ ) {
            if ( components[i] < minimum || components[i] > maximum ) {
                reportValueError(diagnostics, values[i] + " is outside [" + Double.toString(minimum) + ", "
                    + Double.toString(maximum) + "]");
                return false;
            }
        }
        value = new Vector2Dd(components[0], components[1]);
        return true;
    }

    /**
    @return a copy of the value (Vector2Dd is mutable)
    */
    public Vector2Dd getValue()
    {
        return new Vector2Dd(value);
    }

    /**
    @return a copy of the default value
    */
    public Vector2Dd getDefaultValue()
    {
        return new Vector2Dd(defaultValue);
    }

    private static void appendValue(StringBuilder out, Vector2Dd vector)
    {
        final double[] components = {vector.x(), vector.y()};
        for ( int i = 0; i < 2; i++ ) {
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
        final double[] components = {defaultValue.x(), defaultValue.y()};
        for ( int i = 0; ranged && i < 2; i++ ) {
            if ( components[i] < minimum || components[i] > maximum ) {
                return "default value outside its range";
            }
        }
        return "";
    }
}
