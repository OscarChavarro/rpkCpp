#ifndef __COMMAND_LINE_PARSER__
#define __COMMAND_LINE_PARSER__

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
    java::String programName;
    java::String operandsUsage;
    java::String description;
    CommandLineStandardOptions standardOptions;
    java::ArrayList<CommandLineOptionGroup *> groups;
    int minimumOperands;
    int maximumOperands;
    UnknownOptionPolicy unknownOptionPolicy;
    RepetitionPolicy repetitionPolicy;
    bool caseInsensitiveNames;
    bool systemPropertiesEnabled;

    // Groups are registered by address: a parser is not copied
    CommandLineParser(const CommandLineParser &other);
    CommandLineParser &operator=(const CommandLineParser &other);

    bool haveSameName(const java::String &a, const java::String &b) const;
    bool clash(const CommandLineOption &a, const CommandLineOption &b) const;
    CommandLineOption *findLongOption(const java::String &name) const;
    CommandLineOption *findNativeOption(const java::String &name) const;
    CommandLineOption *findShortOption(char letter) const;
    CommandLineOption *findSingleDashOption(const java::String &argument) const;
    void checkOptionDeclaration(const CommandLineOption &option) const;
    java::String nearestSpelling(const java::String &spelling) const;
    static int editDistance(const java::String &a, const java::String &b);
    static bool looksLikeNumber(const java::String &text);
    bool looksLikeOption(const java::String &argument) const;
    void keepOrReject(const java::String &argument, int argumentIndex, CommandLineParseResult &result) const;
    void addOperand(const java::String &argument, int argumentIndex, CommandLineParseResult &result) const;
    bool isIgnoredRepetition(
        const CommandLineOption &option,
        java::ArrayList<const CommandLineOption *> &taken,
        CommandLineParseResult &result) const;
    int takeValues(
        CommandLineOption &option,
        const java::ArrayList<java::String> &arguments,
        const java::ArrayList<int> &argumentIndices,
        int position,
        java::ArrayList<const CommandLineOption *> &taken,
        CommandLineParseResult &result) const;
    void takeAttachedValues(CommandLineOption &option, const java::String &text, CommandLineParseResult &result) const;
    void checkRequirements(CommandLineParseResult &result) const;
    void parseArguments(
        const java::ArrayList<java::String> &arguments,
        const java::ArrayList<int> &argumentIndices,
        CommandLineParseResult &result) const;
    CommandLineParseResult parseList(
        const java::ArrayList<java::String> &arguments,
        const java::ArrayList<int> &argumentIndices);

  public:
    /**
    @param programName the name the help and the messages use
    @param operandsUsage the operands in the usage line, as
    `[options] SCENE.mgf`
    */
    CommandLineParser(const char *programName, const char *operandsUsage);
    ~CommandLineParser();

    /**
    A paragraph that the help writes below the usage line
    */
    void setDescription(const char *text);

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
    (`java::System::setProperty`)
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
    CommandLineParseResult parse(int argc, char **argv);

    /**
    Parses a list of arguments that does not hold the program name
    */
    CommandLineParseResult parse(const java::ArrayList<java::String> &arguments);

    const java::String &getProgramName() const;
    const java::String &getOperandsUsage() const;
    const java::String &getDescription() const;

    /**
    The groups, the standard options (`--help`) first
    */
    int getGroupCount() const;
    const CommandLineOptionGroup &getGroup(int index) const;

    /**
    Prints what the result asks for: the help or the configuration to the
    standard output (exit code 0), or the errors and a hint to standard
    error (exit code 2); the warnings otherwise.
    @return true when the program must exit now with `*exitCode`
    */
    static bool reportOutcome(const CommandLineParser &parser, const CommandLineParseResult &result, int *exitCode);
};

#endif
