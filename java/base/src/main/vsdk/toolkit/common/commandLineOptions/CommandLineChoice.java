package vsdk.toolkit.common.commandLineOptions;

/**
One value of a choice option: the text written on the command line (lower
case words joined by `-`), the integer the program turns into its
enumeration, and the description shown by the help. A program keeps its
tables as private static constants of the class that declares the option.
*/
public final class CommandLineChoice
{
    private final String name;
    private final int value;
    private final String description;

    public CommandLineChoice(String name, int value, String description)
    {
        this.name = name;
        this.value = value;
        this.description = description;
    }

    public String getName()
    {
        return name;
    }

    public int getValue()
    {
        return value;
    }

    public String getDescription()
    {
        return description;
    }
}
