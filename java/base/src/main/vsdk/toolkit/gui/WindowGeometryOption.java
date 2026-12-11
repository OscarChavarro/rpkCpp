package vsdk.toolkit.gui;

import vsdk.toolkit.common.commandLineOptions.CommandLineDiagnostics;
import vsdk.toolkit.common.commandLineOptions.CommandLineOption;

/**
An option whose value is a `WindowGeometry` (`-geometry WxH+X+Y`)
*/
public class WindowGeometryOption extends CommandLineOption
{
    private final WindowGeometry defaultValue;
    private WindowGeometry value;

    public WindowGeometryOption(String name, String description, WindowGeometry defaultValue)
    {
        super(name, 1, "WxH+X+Y", description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        WindowGeometry[] parsed = new WindowGeometry[1];
        if ( !WindowGeometry.parse(values[0], parsed) ) {
            reportValueError(diagnostics, "'" + values[0]
                + "' is not a geometry (WIDTHxHEIGHT+X+Y, any part may be missing)");
            return false;
        }
        value = parsed[0];
        return true;
    }

    public WindowGeometry getValue()
    {
        return value;
    }

    public WindowGeometry getDefaultValue()
    {
        return defaultValue;
    }

    @Override
    public boolean hasValue()
    {
        return isGiven() || !defaultValue.toString().isEmpty();
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        out.append(defaultValue.toString());
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        out.append(value.toString());
    }
}
