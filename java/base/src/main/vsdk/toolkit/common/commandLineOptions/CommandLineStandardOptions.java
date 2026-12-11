package vsdk.toolkit.common.commandLineOptions;

/**
The options every program has: `--help` (`-h`) and, when the program
enables it, `--print-configuration`. The parser registers this group
first.
*/
public class CommandLineStandardOptions extends CommandLineOptionGroup
{
    private final FlagOption help;
    private final FlagOption printConfiguration;
    private boolean printConfigurationEnabled;

    public CommandLineStandardOptions()
    {
        super("help", "Help options");
        help = new FlagOption("help", "Print this help and exit.", false, false);
        printConfiguration = new FlagOption("print-configuration",
            "Print the value of every option, as a command line that gives the same configuration, and exit.",
            false, false);
        printConfigurationEnabled = false;
        help.setShortName('h');
        addOption(help);
    }

    public void enablePrintConfiguration()
    {
        if ( !printConfigurationEnabled ) {
            printConfigurationEnabled = true;
            addOption(printConfiguration);
        }
    }

    public boolean isHelpRequested()
    {
        return help.getValue();
    }

    public boolean isConfigurationRequested()
    {
        return printConfigurationEnabled && printConfiguration.getValue();
    }
}
