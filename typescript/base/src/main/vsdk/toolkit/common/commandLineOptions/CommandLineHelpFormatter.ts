import { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineOption } from "./CommandLineOption.js";
import type { CommandLineParseResult } from "./CommandLineParseResult.js";
import type { CommandLineParser } from "./CommandLineParser.js";

/**
Writes what a program says about its command line, from the declarations
of its options: the help text (wrapped at 79 columns), the Markdown
reference for the documentation, and the `--print-configuration` text.

The output depends only on the declarations and the values, never on the
locale or the platform, so that the help texts of the C++, Java,
TypeScript and Turbo C++ ports are the same, byte for byte.
*/
export class CommandLineHelpFormatter {
    private static readonly LINE_WIDTH = 79;

    private constructor() {}

    private static appendIndent(out: StringBuilder, indent: number): void {
        out.append(" ".repeat(indent));
    }

    /**
    Width, in columns, of the lines of the help
    */
    public static getLineWidth(): number {
        return CommandLineHelpFormatter.LINE_WIDTH;
    }

    /**
    Appends the words of `text` in lines of at most LINE_WIDTH columns (a word
    longer than a line stays whole), each line indented by `indent` spaces and
    ended by a new line
    */
    private static appendWrapped(out: StringBuilder, text: string, indent: number): void {
        let column = 0;
        let position = 0;
        const length = text.length;
        while (position < length) {
            while (position < length && text.charAt(position) === " ") {
                position++;
            }
            if (position >= length) {
                break;
            }
            let end = text.indexOf(" ", position);
            if (end < 0) {
                end = length;
            }
            const wordLength = end - position;
            if (column > 0 && column + 1 + wordLength > CommandLineHelpFormatter.LINE_WIDTH) {
                out.append("\n");
                column = 0;
            }
            if (column === 0) {
                CommandLineHelpFormatter.appendIndent(out, indent);
                column = indent;
            } else {
                out.append(" ");
                column++;
            }
            out.append(text.substring(position, end));
            column += wordLength;
            position = end;
        }
        if (column > 0) {
            out.append("\n");
        }
    }

    /**
    The names of the values, the optional ones between brackets
    (`MAP [SKILL]`), and `...` after the ones of an option that takes all the
    values that follow
    */
    private static valueSynopsis(option: CommandLineOption): string {
        const names = option.getValueNames();
        const minimum = option.getMinimumValueCount();
        const ending = option.isOpenEnded() ? "..." : "";
        if (minimum >= option.getValueCount()) {
            return names + ending;
        }
        let begin = 0;
        for (let i = 0; i < minimum && begin >= 0; i++) {
            begin = names.indexOf(" ", begin);
            if (begin >= 0) {
                begin++;
            }
        }
        if (begin < 0) {
            return names + ending;
        }
        return names.substring(0, begin) + "[" + names.substring(begin) + "]" + ending;
    }

    /**
    `-h, --help`, `--width N`, `--[no-]galerkin-hierarchical`, `-geometry WxH+X+Y`
    */
    private static optionSynopsis(option: CommandLineOption): string {
        let text = "";
        if (option.getShortName() !== "") {
            text += "-" + option.getShortName() + ", ";
        }
        if (option.isNegatable()) {
            text += "--[no-]" + option.getName();
        } else {
            text += option.getSpelling();
        }
        if (option.getValueCount() > 0) {
            text += " " + CommandLineHelpFormatter.valueSynopsis(option);
        }
        return text;
    }

    /**
    The description, and the default value when the option has one (a flag
    only says it when it can be negated)
    */
    private static optionDescription(option: CommandLineOption): string {
        let text = option.getDescription();
        if (option.isRequired()) {
            if (text.length > 0) {
                text += " ";
            }
            return text + "Required.";
        }
        const defaultValue = new StringBuilder();
        if (option.getValueCount() > 0 || option.isNegatable()) {
            option.appendDefaultValue(defaultValue);
        }
        if (defaultValue.length() > 0) {
            if (text.length > 0) {
                text += " ";
            }
            text += "Default: " + defaultValue.toString() + ".";
        }
        return text;
    }

    /**
    ` (with --radiance-method galerkin)` for a group with a requirement
    */
    private static groupCondition(parser: CommandLineParser, groupIndex: number): string {
        const group = parser.getGroup(groupIndex);
        const selector = group.getRequirementSelector();
        if (selector === null) {
            return "";
        }
        const value = selector.getChoiceName(group.getRequirementValue());
        return " (with " + selector.getSpelling() + " " + (value ?? "") + ")";
    }

    public static appendHelp(parser: CommandLineParser, out: StringBuilder): void {
        out.append("Usage: " + parser.getProgramName());
        if (parser.getOperandsUsage().length > 0) {
            out.append(" " + parser.getOperandsUsage());
        }
        out.append("\n");
        if (parser.getDescription().length > 0) {
            out.append("\n");
            CommandLineHelpFormatter.appendWrapped(out, parser.getDescription(), 0);
        }
        for (let g = 0; g < parser.getGroupCount(); g++) {
            const group = parser.getGroup(g);
            if (group.getOptionCount() === 0) {
                continue;
            }
            out.append("\n");
            CommandLineHelpFormatter.appendWrapped(
                out,
                group.getTitle() + CommandLineHelpFormatter.groupCondition(parser, g) + ":",
                0,
            );
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                CommandLineHelpFormatter.appendIndent(out, 2);
                out.append(CommandLineHelpFormatter.optionSynopsis(option) + "\n");
                CommandLineHelpFormatter.appendWrapped(out, CommandLineHelpFormatter.optionDescription(option), 6);
                option.appendHelpDetails(out, "        ", false);
            }
        }
    }

    public static appendMarkdown(parser: CommandLineParser, out: StringBuilder): void {
        out.append("Usage: `" + parser.getProgramName());
        if (parser.getOperandsUsage().length > 0) {
            out.append(" " + parser.getOperandsUsage());
        }
        out.append("`\n");
        if (parser.getDescription().length > 0) {
            out.append("\n" + parser.getDescription() + "\n");
        }
        for (let g = 0; g < parser.getGroupCount(); g++) {
            const group = parser.getGroup(g);
            if (group.getOptionCount() === 0) {
                continue;
            }
            out.append("\n### " + group.getTitle() + "\n\n");
            const selector = group.getRequirementSelector();
            if (selector !== null) {
                const value = selector.getChoiceName(group.getRequirementValue());
                out.append("Only with `" + selector.getSpelling() + " " + (value ?? "") + "`.\n\n");
            }
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                out.append(
                    "- `" +
                        CommandLineHelpFormatter.optionSynopsis(option) +
                        "`: " +
                        CommandLineHelpFormatter.optionDescription(option) +
                        "\n",
                );
                const details = new StringBuilder();
                option.appendHelpDetails(details, "  - ", true);
                out.append(details.toString());
            }
        }
    }

    private static needsQuotes(text: string): boolean {
        if (text.length === 0) {
            return true;
        }
        return !/^[A-Za-z0-9\-_./,:+=@%]+$/.test(text);
    }

    /**
    Appends `text` for a POSIX shell: as it is, or between single quotes
    */
    private static appendQuoted(out: StringBuilder, text: string): void {
        if (!CommandLineHelpFormatter.needsQuotes(text)) {
            out.append(text);
            return;
        }
        out.append("'" + text.split("'").join("'\\''") + "'");
    }

    /**
    Appends the option and the values of `text`, separated by spaces, in a
    line of their own
    */
    private static appendOptionValues(out: StringBuilder, option: CommandLineOption, text: string): void {
        out.append(" \\\n    ");
        out.append(option.getSpelling());
        if (option.getValueCount() === 1) {
            out.append(" ");
            CommandLineHelpFormatter.appendQuoted(out, text);
            return;
        }
        // Several values, separated by single spaces
        for (const piece of text.split(" ")) {
            out.append(" ");
            CommandLineHelpFormatter.appendQuoted(out, piece);
        }
    }

    /**
    The program name, then one line per option of the applicable groups
    that has a value, then the operands, joined by ` \` as a shell command
    line
    */
    public static appendConfiguration(
        parser: CommandLineParser,
        result: CommandLineParseResult,
        out: StringBuilder,
    ): void {
        out.append(parser.getProgramName());
        let openEnded = false;
        // The first group holds --help and --print-configuration
        for (let g = 1; g < parser.getGroupCount(); g++) {
            const group = parser.getGroup(g);
            if (!group.isApplicable()) {
                continue;
            }
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                if (!option.hasValue()) {
                    continue;
                }
                if (option.getValueCount() === 0) {
                    const value = new StringBuilder();
                    option.appendCurrentValue(value);
                    // A flag: on, or off when it can be negated
                    const on = value.toString() === "on";
                    if (!on && !option.isNegatable()) {
                        continue;
                    }
                    out.append(" \\\n    ");
                    out.append(on ? option.getSpelling() : "--no-" + option.getName());
                    openEnded = false;
                    continue;
                }
                openEnded = option.isOpenEnded();
                if (openEnded) {
                    out.append(" \\\n    ");
                    out.append(option.getSpelling());
                    for (let k = 0; k < option.getOccurrenceCount(); k++) {
                        const text = new StringBuilder();
                        option.appendOccurrence(k, text);
                        out.append(" ");
                        CommandLineHelpFormatter.appendQuoted(out, text.toString());
                    }
                    continue;
                }
                for (let k = 0; k < option.getOccurrenceCount(); k++) {
                    const text = new StringBuilder();
                    option.appendOccurrence(k, text);
                    CommandLineHelpFormatter.appendOptionValues(out, option, text.toString());
                }
            }
        }
        if (openEnded && result.getOperandCount() > 0) {
            // Otherwise the last option would take the operands
            out.append(" \\\n    --");
        }
        for (let i = 0; i < result.getOperandCount(); i++) {
            out.append(" \\\n    ");
            CommandLineHelpFormatter.appendQuoted(out, result.getOperand(i));
        }
        out.append("\n");
    }
}
