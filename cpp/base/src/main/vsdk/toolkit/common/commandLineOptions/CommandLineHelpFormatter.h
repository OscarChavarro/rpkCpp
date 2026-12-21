#ifndef __COMMAND_LINE_HELP_FORMATTER__
#define __COMMAND_LINE_HELP_FORMATTER__

#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"

class CommandLineParser;
class CommandLineOption;

/**
Writes what a program says about its command line, from the declarations
of its options: the help text (wrapped at 79 columns), the Markdown
reference for the documentation, and the `--print-configuration` text.
The output depends only on the declarations and the values, never on the
locale or the platform, so that the help texts of the C++, Java,
TypeScript and Turbo C++ ports are the same, byte for byte.
*/
class CommandLineHelpFormatter {
  private:
    static const int LINE_WIDTH = 79;

    CommandLineHelpFormatter();

    static void appendWrapped(java::StringBuilder &out, const java::String &text, int indent);
    static void appendIndent(java::StringBuilder &out, int indent);
    static java::String valueSynopsis(const CommandLineOption &option);
    static java::String optionSynopsis(const CommandLineOption &option);
    static java::String optionDescription(const CommandLineOption &option);
    static java::String groupCondition(const CommandLineParser &parser, int groupIndex);
    static void appendQuoted(java::StringBuilder &out, const java::String &text);
    static void appendOptionValues(
        java::StringBuilder &out, const CommandLineOption &option, const java::String &text);
    static bool needsQuotes(const java::String &text);

  public:
    /**
    Width, in columns, of the lines of the help
    */
    static int getLineWidth();

    static void appendHelp(const CommandLineParser &parser, java::StringBuilder &out);
    static void appendMarkdown(const CommandLineParser &parser, java::StringBuilder &out);

    /**
    The program name, then one line per option of the applicable groups
    that has a value, then the operands, joined by ` \` as a shell command
    line
    */
    static void appendConfiguration(
        const CommandLineParser &parser,
        const CommandLineParseResult &result,
        java::StringBuilder &out);
};

#endif
