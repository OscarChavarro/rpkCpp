package vsdk.toolkit.common.commandLineOptions;

/**
One value from a table of choices. The value is the `int` of the choice,
which the declaring class turns into its enumeration.
*/
public class ChoiceOption extends CommandLineOption
{
    private final CommandLineChoice[] choices;
    private final int defaultValue;
    private int value;

    /**
    @param choices table of choices (a private static table of the declaring
    class)
    @param defaultValue the `value` of one of the choices
    */
    public ChoiceOption(
        String name,
        String valueName,
        String description,
        CommandLineChoice[] choices,
        int defaultValue)
    {
        super(name, 1, valueName, description);
        this.choices = choices.clone();
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    /**
    @return the index of the choice called `name`, or -1
    */
    public int findChoice(String name)
    {
        for ( int i = 0; i < choices.length; i++ ) {
            if ( name.equals(choices[i].getName()) ) {
                return i;
            }
        }
        return -1;
    }

    /**
    Appends the names of the choices separated by ", "
    */
    public void appendChoiceNames(StringBuilder out)
    {
        for ( int i = 0; i < choices.length; i++ ) {
            if ( i > 0 ) {
                out.append(", ");
            }
            out.append(choices[i].getName());
        }
    }

    @Override
    protected boolean parseValues(String[] values, CommandLineDiagnostics diagnostics)
    {
        final int index = findChoice(values[0]);
        if ( index < 0 ) {
            StringBuilder problem = new StringBuilder();
            problem.append("'");
            problem.append(values[0]);
            problem.append("' is not one of ");
            appendChoiceNames(problem);
            reportValueError(diagnostics, problem.toString());
            return false;
        }
        value = choices[index].getValue();
        return true;
    }

    public int getValue()
    {
        return value;
    }

    public int getDefaultValue()
    {
        return defaultValue;
    }

    public int getChoiceCount()
    {
        return choices.length;
    }

    public CommandLineChoice getChoice(int index)
    {
        return choices[index];
    }

    /**
    @return the name of the choice with the given value, or null
    */
    public String getChoiceName(int choiceValue)
    {
        for ( CommandLineChoice choice : choices ) {
            if ( choice.getValue() == choiceValue ) {
                return choice.getName();
            }
        }
        return null;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
        final String name = getChoiceName(defaultValue);
        if ( name != null ) {
            out.append(name);
        }
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        final String name = getChoiceName(value);
        if ( name != null ) {
            out.append(name);
        }
    }

    /**
    One line per choice: its name, padded to the longest name, and its
    description
    */
    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        CommandLineChoiceTable.append(out, indent, markdown, choices);
    }

    @Override
    public String checkDeclaration()
    {
        if ( getChoiceName(defaultValue) == null ) {
            return "default value is not one of the choices";
        }
        for ( int i = 0; i < choices.length; i++ ) {
            for ( int j = i + 1; j < choices.length; j++ ) {
                if ( choices[i].getName().equals(choices[j].getName()) ) {
                    return "choice '" + choices[i].getName() + "' declared twice";
                }
            }
        }
        return "";
    }
}
