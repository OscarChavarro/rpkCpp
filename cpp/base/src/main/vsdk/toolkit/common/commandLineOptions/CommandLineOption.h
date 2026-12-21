#ifndef __COMMAND_LINE_OPTION__
#define __COMMAND_LINE_OPTION__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineDiagnostics.h"

/**
One command line option, which owns its value: the default given when it
is declared, and the value parsed from the command line when it is given
(`isGiven`). A program reads the values after the parse; nothing is written
anywhere while parsing.

The option is written `--name` (style of doc/commandLineOptions.md), and
optionally `-x` with a one letter short name. An option native to the
window system toolkit (`setToolkitNative`) is written with a single dash,
`-name`, as the X Toolkit options.

Subclasses give the value type: they parse the `getValueCount()` values
that follow the option, and write the default and current values as
command line text (for the help and for `--print-configuration`).
*/
class CommandLineOption {
  private:
    java::String name;
    char shortName;
    int valueCount;
    int minimumValueCount;
    java::String impliedValue;
    java::String valueNames;
    java::String description;
    bool given;
    bool present;
    bool toolkitNative;
    bool passedToToolkit;
    bool required;

    // An option is registered by address: it is not copied
    CommandLineOption(const CommandLineOption &other);
    CommandLineOption &operator=(const CommandLineOption &other);

  protected:
    CommandLineOption(const char *name, int valueCount, const char *valueNames, const char *description);

    /**
    Adds the error "option '--name': <problem>" to the diagnostics
    */
    void reportValueError(CommandLineDiagnostics &diagnostics, const java::String &problem) const;

    /**
    Marks the option as given (for a value set without `parse`, as the
    negation of a flag)
    */
    void markGiven();

  public:
    virtual ~CommandLineOption();

    const java::String &getName() const;
    char getShortName() const;
    void setShortName(char letter);
    int getValueCount() const;

    /**
    The number of values that must follow the option: `getValueCount()`,
    unless `setOptionalValues` makes the last ones optional
    */
    int getMinimumValueCount() const;

    /**
    Makes optional the values after the first `minimumCount` ones. They end
    at the next option, and `impliedValue` is the text that takes the place of
    each one that is not given (`--turbo` as `--turbo 200`).
    */
    void setOptionalValues(int minimumCount, const char *impliedValue);

    /**
    Whether the option goes on taking values up to the next option, each one
    as if the option were written again before it
    */
    virtual bool isOpenEnded() const;

    const java::String &getValueNames() const;
    const java::String &getDescription() const;

    /**
    The option as written on the command line: `--name` or, for a toolkit
    native option, `-name`
    */
    java::String getSpelling() const;

    bool isToolkitNative() const;

    /**
    Makes the option native to the window system toolkit: written with a
    single dash. When `passToToolkit` is true, the parser also keeps the
    option and its values in the arguments it hands to the toolkit, which
    reads them itself (Xt, GLUT).
    */
    void setToolkitNative(bool passToToolkit);
    bool isPassedToToolkit() const;
    void setPassedToToolkit(bool passToToolkit);

    bool isGiven() const;

    /**
    Whether the option appeared on the command line, its values valid or
    not (a required option given with a bad value is not reported missing)
    */
    bool isPresent() const;

    /**
    A required option must be given: the parser reports it as missing
    otherwise (unless its group does not apply), and the help writes
    "Required." in place of a default value
    */
    void setRequired();
    bool isRequired() const;

    /**
    Called by the parser with the values that follow the option; the optional
    ones that are missing get their implied text. On success the option
    becomes given.
    @return false, with an error in the diagnostics, when the values do
    not fit the option
    */
    bool parse(const java::String *values, int count, CommandLineDiagnostics &diagnostics);

    /**
    A flag that can be negated answers to `--no-<name>` too
    */
    virtual bool isNegatable() const;

    /**
    Called by the parser for `--no-<name>`; only negatable flags take it
    */
    virtual void negate();

    /**
    @return true when the option has a value (given, or a default); an
    option without value is left out of `--print-configuration`
    */
    virtual bool hasValue() const;

    /**
    Appends the default value as command line text; nothing when there is
    no default
    */
    virtual void appendDefaultValue(java::StringBuilder &out) const = 0;

    /**
    Appends the current value as command line text (values separated by
    spaces)
    */
    virtual void appendCurrentValue(java::StringBuilder &out) const = 0;

    /**
    How many times `--print-configuration` writes the option: once, except
    for an option that keeps the value of each time it is given
    */
    virtual int getOccurrenceCount() const;

    /**
    Appends the value of one of the times that `--print-configuration`
    writes the option, from 0 to `getOccurrenceCount() - 1`
    */
    virtual void appendOccurrence(int index, java::StringBuilder &out) const;

    /**
    Appends the lines that the help writes after the description (the
    choices of a choice option, a range); each line starts with `indent`
    and ends with a new line. With `markdown`, names are written as code.
    */
    virtual void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const;

    /**
    Checks the declaration (a default value inside its range).
    @return an empty text when it is right, or the problem
    */
    virtual java::String checkDeclaration() const;

  protected:
    /**
    Parses exactly `getValueCount()` values (`parse` checks the count)
    */
    virtual bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) = 0;
};

#endif
