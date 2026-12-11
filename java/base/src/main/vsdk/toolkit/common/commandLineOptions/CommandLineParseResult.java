package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
What a parse gives: its status, the diagnostics, the operands, and the
arguments kept for a window system toolkit
*/
public class CommandLineParseResult
{
    public enum ParseStatus {
        /// The program runs (there may be warnings)
        OK,
        /// `--help` was given: the program prints the help and exits 0
        HELP_REQUESTED,
        /// `--print-configuration` was given: the program prints it and exits 0
        CONFIGURATION_REQUESTED,
        /// The command line has errors: the program reports them and exits 2
        ERROR_FOUND
    }

    private ParseStatus status;
    private final CommandLineDiagnostics diagnostics;
    private final ArrayList<String> operands;
    private final ArrayList<String> keptArguments;
    private final ArrayList<Integer> keptArgumentIndices;

    public CommandLineParseResult()
    {
        status = ParseStatus.OK;
        diagnostics = new CommandLineDiagnostics();
        operands = new ArrayList<String>();
        keptArguments = new ArrayList<String>();
        keptArgumentIndices = new ArrayList<Integer>();
    }

    public ParseStatus getStatus()
    {
        return status;
    }

    public void setStatus(ParseStatus newStatus)
    {
        status = newStatus;
    }

    public CommandLineDiagnostics getDiagnostics()
    {
        return diagnostics;
    }

    public int getOperandCount()
    {
        return operands.size();
    }

    public String getOperand(int index)
    {
        return operands.get(index);
    }

    public void addOperand(String operand)
    {
        operands.add(operand);
    }

    public int getKeptArgumentCount()
    {
        return keptArguments.size();
    }

    public String getKeptArgument(int index)
    {
        return keptArguments.get(index);
    }

    /**
    @param argumentIndex index of the argument in `argv`, or -1 when the
    arguments did not come from `argv`
    */
    public void addKeptArgument(String argument, int argumentIndex)
    {
        keptArguments.add(argument);
        keptArgumentIndices.add(argumentIndex);
    }

    /**
    The program name and the kept arguments, in their order, for a toolkit
    that reads its options from `argv`; `argv` must be the array that was
    parsed with `CommandLineParser.parse(int, String[])` (its first element
    is the program name). Java has no `char **` to write back to: the
    remaining arguments are returned as a new array.
    */
    public String[] writeRemainingArguments(int argc, String[] argv)
    {
        ArrayList<String> remaining = new ArrayList<String>();
        remaining.add(argv[0]);
        for ( int index : keptArgumentIndices ) {
            if ( index > 0 && index < argc ) {
                remaining.add(argv[index]);
            }
        }
        return remaining.toArray(new String[0]);
    }
}
