#ifndef __COMMAND_LINE_CHOICE__
#define __COMMAND_LINE_CHOICE__

#include "vsdk/toolkit/common/VSDK.h"

/**
One value of a choice option: the text written on the command line (lower
case words joined by `-`), the integer the program turns into its
enumeration, and the description shown by the help. A program keeps its
tables as private static constants of the class that declares the option.
*/
class CommandLineChoice {
  public:
    const char *name;
    int value;
    const char *description;
};

#endif
