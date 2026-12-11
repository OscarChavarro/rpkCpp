#include "vsdk/toolkit/common/commandLineOptions/CommandLineStandardOptions.h"

CommandLineStandardOptions::CommandLineStandardOptions():
    CommandLineOptionGroup("help", "Help options"),
    help("help", "Print this help and exit.", false, false),
    printConfiguration("print-configuration",
        "Print the value of every option, as a command line that gives the same configuration, and exit.",
        false, false),
    printConfigurationEnabled(false)
{
    help.setShortName('h');
    addOption(help);
}

void
CommandLineStandardOptions::enablePrintConfiguration() {
    if ( !printConfigurationEnabled ) {
        printConfigurationEnabled = true;
        addOption(printConfiguration);
    }
}

bool
CommandLineStandardOptions::isHelpRequested() const {
    return help.getValue();
}

bool
CommandLineStandardOptions::isConfigurationRequested() const {
    return printConfigurationEnabled && printConfiguration.getValue();
}
