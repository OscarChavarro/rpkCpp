#include <cstring>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineChoiceTable.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.h"

/**
Appends the words of `description`, the first one at the current `column`,
wrapped at the width of the help into lines that start at `wrapColumn`
*/
void
CommandLineChoiceTable::appendDescription(java::StringBuilder &out, const char *description, int column, int wrapColumn) {
    int position = 0;
    const int length = static_cast<int>(strlen(description));
    bool firstWord = true;
    while ( position < length ) {
        while ( position < length && description[position] == ' ' ) {
            position++;
        }
        int end = position;
        while ( end < length && description[end] != ' ' ) {
            end++;
        }
        if ( end == position ) {
            break;
        }
        const int wordLength = end - position;
        if ( !firstWord && column + 1 + wordLength > CommandLineHelpFormatter::getLineWidth() ) {
            out.append('\n');
            for ( int c = 0; c < wrapColumn; c++ ) {
                out.append(' ');
            }
            column = wrapColumn;
        } else if ( !firstWord ) {
            out.append(' ');
            column++;
        }
        for ( int c = position; c < end; c++ ) {
            out.append(description[c]);
        }
        column += wordLength;
        firstWord = false;
        position = end;
    }
    out.append('\n');
}

void
CommandLineChoiceTable::append(
    java::StringBuilder &out,
    const java::String &indent,
    bool markdown,
    const CommandLineChoice *choices,
    int choiceCount)
{
    int width = 0;
    for ( int i = 0; i < choiceCount; i++ ) {
        const int length = static_cast<int>(strlen(choices[i].name));
        if ( length > width ) {
            width = length;
        }
    }
    int descriptionColumn = indent.length() + width + 2;
    const bool underName = CommandLineHelpFormatter::getLineWidth() - descriptionColumn < MINIMUM_DESCRIPTION_WIDTH;
    if ( underName ) {
        descriptionColumn = indent.length() + DESCRIPTION_UNDER_NAME_INDENT;
    }
    for ( int i = 0; i < choiceCount; i++ ) {
        const char *description = choices[i].description;
        const bool described = description != nullptr && description[0] != '\0';
        out.append(indent);
        if ( markdown ) {
            out.append('`');
            out.append(choices[i].name);
            out.append('`');
            if ( described ) {
                out.append(": ");
                out.append(description);
            }
            out.append('\n');
            continue;
        }
        out.append(choices[i].name);
        if ( !described ) {
            out.append('\n');
        } else if ( underName ) {
            out.append('\n');
            for ( int c = 0; c < descriptionColumn; c++ ) {
                out.append(' ');
            }
            appendDescription(out, description, descriptionColumn, descriptionColumn);
        } else {
            for ( int pad = static_cast<int>(strlen(choices[i].name)); pad < width + 2; pad++ ) {
                out.append(' ');
            }
            appendDescription(out, description, descriptionColumn, descriptionColumn);
        }
    }
}
