#ifndef __COMMAND_LINE_PARSER__
#define __COMMAND_LINE_PARSER__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineStandardOptions.h"

/**
The command line of a program: its option groups and operands. The parser
walks the arguments once, gives each option its values, and collects the
operands, the diagnostics and the arguments kept for a toolkit in a
`CommandLineParseResult`. It never throws and never exits: the program
calls `reportOutcome` and decides.

The style is the one of doc/commandLineOptions.md: `--name`, `--name value`,
`--name=value` (several values separated by commas after `=`), `--no-name`
for negatable flags, one letter `-x` short names, `--` to end the options,
exact names (no abbreviations), and options native to the window system
toolkit written with a single dash (`-geometry`).

Every parser has `--help` (`-h`); `--print-configuration` when enabled.
*/
class CommandLineParser {
  public:
    enum UnknownOptionPolicy {
        /// An unknown option is an error
        REJECT_UNKNOWN_OPTIONS = 0,
        /// Unknown options are kept for a window system toolkit (and, when the
        /// program takes no operands, the other arguments too, as they may be
        /// values of the toolkit's options)
        KEEP_UNKNOWN_OPTIONS = 1,
        /// An unknown option is a warning, and the program goes on without it
        WARN_ABOUT_UNKNOWN_OPTIONS = 2
    };

    enum RepetitionPolicy {
        /// The last time that an option is given wins
        LAST_OCCURRENCE_WINS = 0,
        /// The first time that an option is given wins, and the others are
        /// ignored, with a warning for the ones that have a value
        FIRST_OCCURRENCE_WINS = 1
    };

    enum Limits {
        /// Maximum number of operands without limit
        UNLIMITED_OPERANDS = -1,
        /// Largest number of values an option may take
        MAXIMUM_VALUE_COUNT = 8
    };

    enum ExitCodes {
        EXIT_CODE_SUCCESS = 0,
        EXIT_CODE_USAGE_ERROR = 2
    };

  private:
    String programName;
    String operandsUsage;
    String description;
    CommandLineStandardOptions standardOptions;
    /// BORROW: elements are `standardOptions` and the groups of the caller; they must outlive this
    /// parser; never deleted here.
    ArrayList<CommandLineOptionGroup *> groups;
    int minimumOperands;
    int maximumOperands;
    UnknownOptionPolicy unknownOptionPolicy;
    RepetitionPolicy repetitionPolicy;
    BOOLEAN caseInsensitiveNames;
    BOOLEAN systemPropertiesEnabled;

    // Groups are registered by address: a parser is not copied
    CommandLineParser(const CommandLineParser &other);
    CommandLineParser &operator=(const CommandLineParser &other);

    BOOLEAN haveSameName(const String &a, const String &b) const;
    static BOOLEAN isSpelledWithLetter(const CommandLineOption &option, char letter);
    BOOLEAN clash(const CommandLineOption &a, const CommandLineOption &b) const;
    /// BORROW (return): option of one of the groups, or null; valid while its group lives; never
    /// deleted by the caller.
    CommandLineOption *findLongOption(const String &name) const;
    /// BORROW (return): option of one of the groups, or null; valid while its group lives; never
    /// deleted by the caller.
    CommandLineOption *findNativeOption(const String &name) const;
    /// BORROW (return): option of one of the groups, or null; valid while its group lives; never
    /// deleted by the caller.
    CommandLineOption *findShortOption(char letter) const;
    /// BORROW (return): option of one of the groups, or null; valid while its group lives; never
    /// deleted by the caller.
    CommandLineOption *findSingleDashOption(const String &argument) const;
    void checkOptionDeclaration(const CommandLineOption &option) const;
    String nearestSpelling(const String &spelling) const;
    static int editDistance(const String &a, const String &b);
    static BOOLEAN looksLikeNumber(const String &text);
    BOOLEAN looksLikeOption(const String &argument) const;
    void keepOrReject(const String &argument, int argumentIndex, CommandLineParseResult &result) const;
    void addOperand(const String &argument, int argumentIndex, CommandLineParseResult &result) const;
    BOOLEAN isIgnoredRepetition(
        const CommandLineOption &option,
        ArrayList<const CommandLineOption *> &taken,
        CommandLineParseResult &result) const;
    int takeValues(
        CommandLineOption &option,
        const ArrayList<String> &arguments,
        const ArrayList<int> &argumentIndices,
        int position,
        ArrayList<const CommandLineOption *> &taken,
        CommandLineParseResult &result) const;
    void takeAttachedValues(CommandLineOption &option, const String &text, CommandLineParseResult &result) const;
    void checkRequirements(CommandLineParseResult &result) const;
    void parseArguments(
        const ArrayList<String> &arguments,
        const ArrayList<int> &argumentIndices,
        CommandLineParseResult &result) const;
    CommandLineParseResult parseList(
        const ArrayList<String> &arguments,
        const ArrayList<int> &argumentIndices);

  public:
    /**
    @param programNameRef the name the help and the messages use
    @param operandsUsageRef the operands in the usage line, as
    `[options] SCENE.mgf`
    */
    /// BORROW: `programNameRef`, `operandsUsageRef`: valid during the call; never deleted here.
    CommandLineParser(const char *programNameRef, const char *operandsUsageRef);
    ~CommandLineParser();

    /**
    A paragraph that the help writes below the usage line
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    void setDescription(const char *textRef);

    /**
    The number of operands the program takes, `maximum` may be
    `UNLIMITED_OPERANDS` (by default the program takes none)
    */
    void setOperandCount(int minimum, int maximum);
    void setUnknownOptionPolicy(UnknownOptionPolicy policy);

    /**
    What happens with an option given several times (by default, the last
    one wins)
    */
    void setRepetitionPolicy(RepetitionPolicy policy);

    /**
    Takes the names of the options in upper or lower case, as `-WIDTH` for
    `-width`; one letter names stay exact. Called before `addGroup`.
    */
    void enableCaseInsensitiveNames();
    void enablePrintConfiguration();

    /**
    Takes `-Dkey=value` arguments as Java system properties
    (`System::setProperty`)
    */
    void enableSystemProperties();

    /**
    Registers a group (not owned). Two options with the same name, or a
    declaration that is wrong (`CommandLineOption::checkDeclaration`), are
    programming errors, reported through `Logger` as fatal errors.
    */
    void addGroup(CommandLineOptionGroup &group);

    /**
    Parses `argv[1]` to `argv[argc - 1]` (`argv[0]` is the program)
    */
    /// BORROW: `argvRef`: valid during the call; never deleted here.
    CommandLineParseResult parse(int argc, char **argvRef);

    /**
    Parses a list of arguments that does not hold the program name
    */
    CommandLineParseResult parse(const ArrayList<String> &arguments);

    const String &getProgramName() const;
    const String &getOperandsUsage() const;
    const String &getDescription() const;

    /**
    The groups, the standard options (`--help`) first
    */
    int getGroupCount() const;
    const CommandLineOptionGroup &getGroup(int index) const;

    /**
    Prints what the result asks for: the help or the configuration to the
    standard output (exit code 0), or the errors and a hint to standard
    error (exit code 2); the warnings otherwise.
    @return TRUE when the program must exit now with `*exitCode`
    */
    /// BORROW: `exitCodeRef`: valid during the call; never deleted here.
    static BOOLEAN reportOutcome(const CommandLineParser &parser, const CommandLineParseResult &result, int *exitCodeRef);
};

#endif
