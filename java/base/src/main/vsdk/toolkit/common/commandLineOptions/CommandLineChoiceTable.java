package vsdk.toolkit.common.commandLineOptions;

/**
Writes the choices of `ChoiceOption` and `ChoiceListOption` in the help:
one line per choice, the descriptions in a column and wrapped at the width
of the help (`CommandLineHelpFormatter.getLineWidth`), or a Markdown list.
When the longest name leaves the column too narrow, each description goes
under its name instead
*/
public final class CommandLineChoiceTable
{
    /// Fewest columns a description column may have beside the names
    private static final int MINIMUM_DESCRIPTION_WIDTH = 30;
    /// Indent of a description under its name, after the indent of the names
    private static final int DESCRIPTION_UNDER_NAME_INDENT = 4;

    private CommandLineChoiceTable()
    {
    }

    /**
    Appends the words of `description`, the first one at the current `column`,
    wrapped at the width of the help into lines that start at `wrapColumn`
    */
    private static void appendDescription(StringBuilder out, String description, int startColumn, int wrapColumn)
    {
        int column = startColumn;
        int position = 0;
        final int length = description.length();
        boolean firstWord = true;
        while ( position < length ) {
            while ( position < length && description.charAt(position) == ' ' ) {
                position++;
            }
            int end = position;
            while ( end < length && description.charAt(end) != ' ' ) {
                end++;
            }
            if ( end == position ) {
                break;
            }
            final int wordLength = end - position;
            if ( !firstWord && column + 1 + wordLength > CommandLineHelpFormatter.getLineWidth() ) {
                out.append('\n');
                for ( int c = 0; c < wrapColumn; c++ ) {
                    out.append(' ');
                }
                column = wrapColumn;
            }
            else if ( !firstWord ) {
                out.append(' ');
                column++;
            }
            out.append(description, position, end);
            column += wordLength;
            firstWord = false;
            position = end;
        }
        out.append('\n');
    }

    public static void append(
        StringBuilder out,
        String indent,
        boolean markdown,
        CommandLineChoice[] choices)
    {
        int width = 0;
        for ( CommandLineChoice choice : choices ) {
            final int length = choice.getName().length();
            if ( length > width ) {
                width = length;
            }
        }
        int descriptionColumn = indent.length() + width + 2;
        final boolean underName =
            CommandLineHelpFormatter.getLineWidth() - descriptionColumn < MINIMUM_DESCRIPTION_WIDTH;
        if ( underName ) {
            descriptionColumn = indent.length() + DESCRIPTION_UNDER_NAME_INDENT;
        }
        for ( CommandLineChoice choice : choices ) {
            final String description = choice.getDescription();
            final boolean described = description != null && !description.isEmpty();
            out.append(indent);
            if ( markdown ) {
                out.append('`');
                out.append(choice.getName());
                out.append('`');
                if ( described ) {
                    out.append(": ");
                    out.append(description);
                }
                out.append('\n');
                continue;
            }
            out.append(choice.getName());
            if ( !described ) {
                out.append('\n');
            }
            else if ( underName ) {
                out.append('\n');
                for ( int c = 0; c < descriptionColumn; c++ ) {
                    out.append(' ');
                }
                appendDescription(out, description, descriptionColumn, descriptionColumn);
            }
            else {
                for ( int pad = choice.getName().length(); pad < width + 2; pad++ ) {
                    out.append(' ');
                }
                appendDescription(out, description, descriptionColumn, descriptionColumn);
            }
        }
    }
}
