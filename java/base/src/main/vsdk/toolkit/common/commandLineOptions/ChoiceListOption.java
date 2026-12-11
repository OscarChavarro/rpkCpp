package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
A comma-separated list of choices, each one given at most once
*/
public class ChoiceListOption extends CommandLineOption
{
    private final CommandLineChoice[] choices;
    private ArrayList<Integer> values;

    public ChoiceListOption(
        String name,
        String valueName,
        String description,
        CommandLineChoice[] choices)
    {
        super(name, 1, valueName, description);
        this.choices = choices.clone();
        this.values = new ArrayList<Integer>();
    }

    private int findChoice(String name)
    {
        for ( int i = 0; i < choices.length; i++ ) {
            if ( name.equals(choices[i].getName()) ) {
                return i;
            }
        }
        return -1;
    }

    @Override
    protected boolean parseValues(String[] texts, CommandLineDiagnostics diagnostics)
    {
        ArrayList<Integer> parsed = new ArrayList<Integer>();
        final String text = texts[0];
        int begin = 0;
        while ( begin <= text.length() ) {
            int comma = text.indexOf(',', begin);
            if ( comma < 0 ) {
                comma = text.length();
            }
            final String name = text.substring(begin, comma);
            final int index = findChoice(name);
            if ( index < 0 ) {
                StringBuilder problem = new StringBuilder();
                problem.append("'");
                problem.append(name);
                problem.append("' is not one of ");
                for ( int i = 0; i < choices.length; i++ ) {
                    if ( i > 0 ) {
                        problem.append(", ");
                    }
                    problem.append(choices[i].getName());
                }
                reportValueError(diagnostics, problem.toString());
                return false;
            }
            if ( parsed.contains(choices[index].getValue()) ) {
                reportValueError(diagnostics, "'" + name + "' is given twice");
                return false;
            }
            parsed.add(choices[index].getValue());
            begin = comma + 1;
        }
        values = parsed;
        return true;
    }

    public int getValueListSize()
    {
        return values.size();
    }

    public int getValueAt(int index)
    {
        return values.get(index);
    }

    public boolean containsValue(int choiceValue)
    {
        return values.contains(choiceValue);
    }

    @Override
    public boolean hasValue()
    {
        return values.size() > 0;
    }

    @Override
    public void appendDefaultValue(StringBuilder out)
    {
    }

    @Override
    public void appendCurrentValue(StringBuilder out)
    {
        for ( int i = 0; i < values.size(); i++ ) {
            if ( i > 0 ) {
                out.append(',');
            }
            for ( CommandLineChoice choice : choices ) {
                if ( choice.getValue() == values.get(i) ) {
                    out.append(choice.getName());
                    break;
                }
            }
        }
    }

    @Override
    public void appendHelpDetails(StringBuilder out, String indent, boolean markdown)
    {
        CommandLineChoiceTable.append(out, indent, markdown, choices);
    }
}
