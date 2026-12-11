#ifndef __COMMAND_LINE_CHOICE_TABLE__
#define __COMMAND_LINE_CHOICE_TABLE__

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
    static const int MINIMUM_DESCRIPTION_WIDTH = 30;
    /// Indent of a description under its name, after the indent of the names
    static const int DESCRIPTION_UNDER_NAME_INDENT = 4;

    CommandLineChoiceTable();
    static void appendDescription(java::StringBuilder &out, const char *description, int column, int wrapColumn);

  public:
    static void append(
        java::StringBuilder &out,
        const java::String &indent,
        bool markdown,
        const CommandLineChoice *choices,
        int choiceCount);
};

#endif
