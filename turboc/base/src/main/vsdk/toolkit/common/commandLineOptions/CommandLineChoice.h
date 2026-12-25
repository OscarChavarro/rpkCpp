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
  private:
    /// BORROW: string constant; never deleted.
    const char *nameRef;
    int value;
    /// BORROW: string constant; never deleted.
    const char *descriptionRef;

  public:
    /// BORROW: `nameRef`: kept in attribute `nameRef` (see its owner); never deleted here.
    /// BORROW: `descriptionRef`: kept in attribute `descriptionRef` (see its owner); never deleted
    /// here.
    CommandLineChoice(const char *nameRef, int value, const char *descriptionRef):
        nameRef(nameRef), value(value), descriptionRef(descriptionRef) {}

    /// BORROW (return): attribute `nameRef`; never deleted by the caller.
    const char *getName() const { return nameRef; }
    int getValue() const { return value; }
    /// BORROW (return): attribute `descriptionRef`; never deleted by the caller.
    const char *getDescription() const { return descriptionRef; }
};

#endif
