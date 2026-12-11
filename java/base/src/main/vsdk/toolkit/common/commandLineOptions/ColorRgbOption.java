package vsdk.toolkit.common.commandLineOptions;

import vsdk.toolkit.common.color.ColorRgb;

/**
A color as three real numbers, with an optional range for every component.
It can be declared without a default value: then it has a value only when
given (`hasValue`).
*/
public class ColorRgbOption extends CommandLineOption
{
    private final ColorRgb defaultValue;
    private ColorRgb value;
    private final boolean withDefault;
    private boolean ranged;
    private double minimum;
    private double maximum;

    public ColorRgbOption(String name, String valueNames, String description, ColorRgb defaultValue)
    {
        super(name, 3, valueNames, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.withDefault = true;
        this.ranged = false;
        this.minimum = 0.0;
        this.maximum = 0.0;
    }

    /**
    An option without a default value: it has a value only when given
    */
    public ColorRgbOption(String name, String valueNames, String description)
    {
        super(name, 3, valueNames, description);
        this.defaultValue = new ColorRgb(0.0, 0.0, 0.0);
        this.value = this.defaultValue;
        this.withDefault = false;
        this.ranged = false;
        this.minimum = 0.0;
        this.maximum = 0.0;
    }

    @Override
    public boolean hasValue()
    {
        return withDefault || isGiven();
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
        value = new ColorRgb(components[0], components[1], components[2]);
        return true;
    }

    public ColorRgb getValue()
    {
        return value;
    }

    public ColorRgb getDefaultValue()
    {
        return defaultValue;
    }

    private static void appendValue(StringBuilder out, ColorRgb color)
    {
        final double[] components = {color.getR(), color.getG(), color.getB()};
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
        if ( withDefault ) {
            appendValue(out, defaultValue);
        }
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
        final double[] components = {defaultValue.getR(), defaultValue.getG(), defaultValue.getB()};
        for ( int i = 0; withDefault && ranged && i < 3; i++ ) {
            if ( components[i] < minimum || components[i] > maximum ) {
                return "default value outside its range";
            }
        }
        return "";
    }
}
