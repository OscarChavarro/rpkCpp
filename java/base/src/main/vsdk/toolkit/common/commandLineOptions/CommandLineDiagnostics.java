package vsdk.toolkit.common.commandLineOptions;

import java.util.ArrayList;

/**
The messages of a command line parse: errors (the program must not run) and
warnings (the program runs, the message tells the user that part of the
command line has no effect). Messages keep the order in which they were
found.
*/
public class CommandLineDiagnostics
{
    public enum Severity {
        ERROR_MESSAGE,
        WARNING_MESSAGE
    }

    private final ArrayList<String> messages;
    private final ArrayList<Severity> severities;
    private int errorCount;

    public CommandLineDiagnostics()
    {
        messages = new ArrayList<String>();
        severities = new ArrayList<Severity>();
        errorCount = 0;
    }

    public void addError(String message)
    {
        messages.add(message);
        severities.add(Severity.ERROR_MESSAGE);
        errorCount++;
    }

    public void addWarning(String message)
    {
        messages.add(message);
        severities.add(Severity.WARNING_MESSAGE);
    }

    public int size()
    {
        return messages.size();
    }

    public String getMessage(int index)
    {
        return messages.get(index);
    }

    public boolean isError(int index)
    {
        return severities.get(index) == Severity.ERROR_MESSAGE;
    }

    public int getErrorCount()
    {
        return errorCount;
    }

    public int getWarningCount()
    {
        return size() - errorCount;
    }

    public boolean hasErrors()
    {
        return errorCount > 0;
    }
}
