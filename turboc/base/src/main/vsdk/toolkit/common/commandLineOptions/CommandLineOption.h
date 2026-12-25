#ifndef __COMMAND_LINE_OPTION__
#define __COMMAND_LINE_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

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
    String name;
    char shortName;
    int valueCount;
    int minimumValueCount;
    String impliedValue;
    String valueNames;
    String description;
    BOOLEAN given;
    BOOLEAN present;
    BOOLEAN toolkitNative;
    BOOLEAN passedToToolkit;
    BOOLEAN required;

    // An option is registered by address: it is not copied
    CommandLineOption(const CommandLineOption &other);
    CommandLineOption &operator=(const CommandLineOption &other);

  protected:
    /// BORROW: `nameRef`, `valueNamesRef`, `descriptionRef`: valid during the call; never deleted
    /// here.
    CommandLineOption(const char *nameRef, int valueCount, const char *valueNamesRef, const char *descriptionRef);

    /**
    Adds the error "option '--name': <problem>" to the diagnostics
    */
    void reportValueError(CommandLineDiagnostics &diagnostics, const String &problem) const;

    /**
    Marks the option as given (for a value set without `parse`, as the
    negation of a flag)
    */
    void markGiven();

  public:
    virtual ~CommandLineOption();

    const String &getName() const;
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
    at the next option, and `impliedValueRef` is the text that takes the place of
    each one that is not given (`--turbo` as `--turbo 200`).
    */
    /// BORROW: `impliedValueRef`: valid during the call; never deleted here.
    void setOptionalValues(int minimumCount, const char *impliedValueRef);

    /**
    Whether the option goes on taking values up to the next option, each one
    as if the option were written again before it
    */
    virtual BOOLEAN isOpenEnded() const;

    const String &getValueNames() const;
    const String &getDescription() const;

    /**
    The option as written on the command line: `--name` or, for a toolkit
    native option, `-name`
    */
    String getSpelling() const;

    BOOLEAN isToolkitNative() const;

    /**
    Makes the option native to the window system toolkit: written with a
    single dash. When `passToToolkit` is TRUE, the parser also keeps the
    option and its values in the arguments it hands to the toolkit, which
    reads them itself (Xt, GLUT).
    */
    void setToolkitNative(BOOLEAN passToToolkit);
    BOOLEAN isPassedToToolkit() const;
    void setPassedToToolkit(BOOLEAN passToToolkit);

    BOOLEAN isGiven() const;

    /**
    Whether the option appeared on the command line, its values valid or
    not (a required option given with a bad value is not reported missing)
    */
    BOOLEAN isPresent() const;

    /**
    A required option must be given: the parser reports it as missing
    otherwise (unless its group does not apply), and the help writes
    "Required." in place of a default value
    */
    void setRequired();
    BOOLEAN isRequired() const;

    /**
    Called by the parser with the values that follow the option; the optional
    ones that are missing get their implied text. On success the option
    becomes given.
    @return FALSE, with an error in the diagnostics, when the values do
    not fit the option
    */
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parse(const String *valuesRef, int count, CommandLineDiagnostics &diagnostics);

    /**
    A flag that can be negated answers to `--no-<name>` too
    */
    virtual BOOLEAN isNegatable() const;

    /**
    Called by the parser for `--no-<name>`; only negatable flags take it
    */
    virtual void negate();

    /**
    @return TRUE when the option has a value (given, or a default); an
    option without value is left out of `--print-configuration`
    */
    virtual BOOLEAN hasValue() const;

    /**
    Appends the default value as command line text; nothing when there is
    no default
    */
    virtual void appendDefaultValue(StringBuilder &out) const = 0;

    /**
    Appends the current value as command line text (values separated by
    spaces)
    */
    virtual void appendCurrentValue(StringBuilder &out) const = 0;

    /**
    How many times `--print-configuration` writes the option: once, except
    for an option that keeps the value of each time it is given
    */
    virtual int getOccurrenceCount() const;

    /**
    Appends the value of one of the times that `--print-configuration`
    writes the option, from 0 to `getOccurrenceCount() - 1`
    */
    virtual void appendOccurrence(int index, StringBuilder &out) const;

    /**
    Appends the lines that the help writes after the description (the
    choices of a choice option, a range); each line starts with `indent`
    and ends with a new line. With `markdown`, names are written as code.
    */
    virtual void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;

    /**
    Checks the declaration (a default value inside its range).
    @return an empty text when it is right, or the problem
    */
    virtual String checkDeclaration() const;

  protected:
    /**
    Parses exactly `getValueCount()` values (`parse` checks the count)
    */
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    virtual BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics) = 0;
};

#endif
