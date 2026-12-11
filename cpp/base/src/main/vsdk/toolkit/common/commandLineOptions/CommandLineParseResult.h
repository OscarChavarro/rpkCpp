#ifndef __COMMAND_LINE_PARSE_RESULT__
#define __COMMAND_LINE_PARSE_RESULT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineDiagnostics.h"

/**
What a `CommandLineParser` found besides the option values: the status,
the diagnostics, the operands, and the arguments kept for a window system
toolkit (unknown options under the `KEEP_UNKNOWN_OPTIONS` policy, and the
toolkit native options passed to the toolkit).
*/
class CommandLineParseResult {
  public:
    // Not `Status`: Xlib defines a `Status` macro
    enum ParseStatus {
        /// The program runs (there may be warnings)
        OK = 0,
        /// `--help` was given: the program prints the help and exits 0
        HELP_REQUESTED = 1,
        /// `--print-configuration` was given: the program prints it and exits 0
        CONFIGURATION_REQUESTED = 2,
        /// The command line has errors: the program reports them and exits 2
        ERROR_FOUND = 3
    };

  private:
    ParseStatus status;
    CommandLineDiagnostics diagnostics;
    java::ArrayList<java::String> operands;
    java::ArrayList<java::String> keptArguments;
    java::ArrayList<int> keptArgumentIndices;

  public:
    CommandLineParseResult();

    ParseStatus getStatus() const;
    void setStatus(ParseStatus newStatus);
    CommandLineDiagnostics &getDiagnostics();
    const CommandLineDiagnostics &getDiagnostics() const;

    int getOperandCount() const;
    const java::String &getOperand(int index) const;
    void addOperand(const java::String &operand);

    int getKeptArgumentCount() const;
    const java::String &getKeptArgument(int index) const;

    /**
    @param argumentIndex index of the argument in `argv`, or -1 when the
    arguments did not come from `argv`
    */
    void addKeptArgument(const java::String &argument, int argumentIndex);

    /**
    Leaves in `argv` the program name and the kept arguments, in their
    order, for a toolkit that reads its options from `argc`/`argv`
    (`XtOpenDisplay`, `glutInit`); `argv` must be the array that was
    parsed.
    */
    void writeRemainingArguments(int *argc, char **argv) const;
};

#endif
