#ifndef __COMMAND_LINE_STANDARD_OPTS__
#define __COMMAND_LINE_STANDARD_OPTS__

#include "vsdk/toolkit/common/VSDK.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"

/**
The options every `CommandLineParser` has: `--help` (`-h`), and
`--print-configuration` when the program enables it.
*/
class CommandLineStandardOptions : public CommandLineOptionGroup {
  private:
    FlagOption help;
    FlagOption printConfiguration;
    BOOLEAN printConfigurationEnabled;

  public:
    CommandLineStandardOptions();

    void enablePrintConfiguration();
    BOOLEAN isHelpRequested() const;
    BOOLEAN isConfigurationRequested() const;
};

#endif
