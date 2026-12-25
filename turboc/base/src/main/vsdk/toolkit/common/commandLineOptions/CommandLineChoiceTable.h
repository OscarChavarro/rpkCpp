#ifndef __COMMAND_LINE_CHOICE_TABLE__
#define __COMMAND_LINE_CHOICE_TABLE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.h"

/**
Writes the choices of `ChoiceOption` and `ChoiceListOption` in the help:
one line per choice, the descriptions in a column and wrapped at the width
of the help (`CommandLineHelpFormatter::getLineWidth`), or a Markdown list.
When the longest name leaves the column too narrow, each description goes
under its name instead
*/
class CommandLineChoiceTable {
  private:
    /// Fewest columns a description column may have beside the names
    enum { MINIMUM_DESCRIPTION_WIDTH = 30 };
    /// Indent of a description under its name, after the indent of the names
    enum { DESCRIPTION_UNDER_NAME_INDENT = 4 };

    CommandLineChoiceTable();
    /// BORROW: `descriptionRef`: valid during the call; never deleted here.
    static void appendDescription(StringBuilder &out, const char *descriptionRef, int column, int wrapColumn);

  public:
    /// BORROW: `choicesRef`: valid during the call; never deleted here.
    static void append(
        StringBuilder &out,
        const String &indent,
        BOOLEAN markdown,
        const CommandLineChoice *choicesRef,
        int choiceCount);
};

#endif
