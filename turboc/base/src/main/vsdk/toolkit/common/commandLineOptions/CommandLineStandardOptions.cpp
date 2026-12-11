#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineStandardOptions.h"

CommandLineStandardOptions::CommandLineStandardOptions():
    CommandLineOptionGroup("help", "Help options"),
    help("help", "Print this help and exit.", FALSE, FALSE),
    printConfiguration("print-configuration",
        "Print the value of every option, as a command line that gives the same configuration, and exit.",
        FALSE, FALSE),
    printConfigurationEnabled(FALSE)
{
    help.setShortName('h');
    addOption(help);
}

void
CommandLineStandardOptions::enablePrintConfiguration() {
    if ( !printConfigurationEnabled ) {
        printConfigurationEnabled = TRUE;
        addOption(printConfiguration);
    }
}

BOOLEAN
CommandLineStandardOptions::isHelpRequested() const {
    return help.getValue();
}

BOOLEAN
CommandLineStandardOptions::isConfigurationRequested() const {
    return printConfigurationEnabled && printConfiguration.getValue();
}
