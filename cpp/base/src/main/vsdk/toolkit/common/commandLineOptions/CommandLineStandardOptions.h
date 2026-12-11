#ifndef __COMMAND_LINE_STANDARD_OPTIONS__
#define __COMMAND_LINE_STANDARD_OPTIONS__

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
    bool printConfigurationEnabled;

  public:
    CommandLineStandardOptions();

    void enablePrintConfiguration();
    bool isHelpRequested() const;
    bool isConfigurationRequested() const;
};

#endif
