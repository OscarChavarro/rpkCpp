import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineChoice } from "./CommandLineChoice.js";
import { CommandLineHelpFormatter } from "./CommandLineHelpFormatter.js";

/**
Writes the choices of `ChoiceOption` and `ChoiceListOption` in the help:
one line per choice, the descriptions in a column and wrapped at the width
of the help (`CommandLineHelpFormatter.getLineWidth`), or a Markdown list.
When the longest name leaves the column too narrow, each description goes
under its name instead
*/
export class CommandLineChoiceTable {
    /// Fewest columns a description column may have beside the names
    private static readonly MINIMUM_DESCRIPTION_WIDTH = 30;

    /// Indent of a description under its name, after the indent of the names
    private static readonly DESCRIPTION_UNDER_NAME_INDENT = 4;

    private constructor() {}

    /**
    Appends the words of `description`, the first one at the current `column`,
    wrapped at the width of the help into lines that start at `wrapColumn`
    */
    private static appendDescription(
        out: StringBuilder,
        description: string,
        column: number,
        wrapColumn: number,
    ): void {
        let position = 0;
        const length = description.length;
        let firstWord = true;
        while (position < length) {
            while (position < length && description.charAt(position) === " ") {
                position++;
            }
            let end = position;
            while (end < length && description.charAt(end) !== " ") {
                end++;
            }
            if (end === position) {
                break;
            }
            const wordLength = end - position;
            if (!firstWord && column + 1 + wordLength > CommandLineHelpFormatter.getLineWidth()) {
                out.append("\n" + " ".repeat(wrapColumn));
                column = wrapColumn;
            } else if (!firstWord) {
                out.append(" ");
                column++;
            }
            out.append(description.substring(position, end));
            column += wordLength;
            firstWord = false;
            position = end;
        }
        out.append("\n");
    }

    public static append(
        out: StringBuilder,
        indent: string,
        markdown: boolean,
        choices: readonly CommandLineChoice[],
    ): void {
        let width = 0;
        for (const choice of choices) {
            if (choice.getName().length > width) {
                width = choice.getName().length;
            }
        }
        let descriptionColumn = indent.length + width + 2;
        const underName =
            CommandLineHelpFormatter.getLineWidth() - descriptionColumn <
            CommandLineChoiceTable.MINIMUM_DESCRIPTION_WIDTH;
        if (underName) {
            descriptionColumn = indent.length + CommandLineChoiceTable.DESCRIPTION_UNDER_NAME_INDENT;
        }
        for (const choice of choices) {
            const description = choice.getDescription();
            const described = description.length > 0;
            out.append(indent);
            if (markdown) {
                out.append("`" + choice.getName() + "`");
                if (described) {
                    out.append(": " + description);
                }
                out.append("\n");
                continue;
            }
            out.append(choice.getName());
            if (!described) {
                out.append("\n");
            } else if (underName) {
                out.append("\n" + " ".repeat(descriptionColumn));
                CommandLineChoiceTable.appendDescription(out, description, descriptionColumn, descriptionColumn);
            } else {
                out.append(" ".repeat(width + 2 - choice.getName().length));
                CommandLineChoiceTable.appendDescription(out, description, descriptionColumn, descriptionColumn);
            }
        }
    }
}
