import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";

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
export abstract class CommandLineOption {
    private readonly name: string;
    private shortName = "";
    private readonly valueCount: number;
    private minimumValueCount: number;
    private impliedValue = "";
    private readonly valueNames: string;
    private readonly description: string;
    private given = false;
    private present = false;
    private toolkitNative = false;
    private passedToToolkit = false;
    private required = false;

    protected constructor(name: string, valueCount: number, valueNames: string | null, description: string | null) {
        this.name = name;
        this.valueCount = valueCount;
        this.minimumValueCount = valueCount;
        this.valueNames = valueNames ?? "";
        this.description = description ?? "";
    }

    /**
    Adds the error "option '--name': <problem>" to the diagnostics
    */
    protected reportValueError(diagnostics: CommandLineDiagnostics, problem: string): void {
        diagnostics.addError("option '" + this.getSpelling() + "': " + problem);
    }

    /**
    Marks the option as given (for a value set without `parse`, as the
    negation of a flag)
    */
    protected markGiven(): void {
        this.given = true;
        this.present = true;
    }

    public getName(): string {
        return this.name;
    }

    /**
    @return the one letter short name, or an empty text when the option has
    none
    */
    public getShortName(): string {
        return this.shortName;
    }

    public setShortName(letter: string): void {
        this.shortName = letter;
    }

    public getValueCount(): number {
        return this.valueCount;
    }

    /**
    The number of values that must follow the option: `getValueCount()`,
    unless `setOptionalValues` makes the last ones optional
    */
    public getMinimumValueCount(): number {
        return this.minimumValueCount;
    }

    /**
    Makes optional the values after the first `minimumCount` ones. They end
    at the next option, and `implied` is the text that takes the place of
    each one that is not given (`--turbo` as `--turbo 200`).
    */
    public setOptionalValues(minimumCount: number, implied: string): void {
        this.minimumValueCount = minimumCount;
        this.impliedValue = implied;
    }

    /**
    Whether the option goes on taking values up to the next option, each one
    as if the option were written again before it
    */
    public isOpenEnded(): boolean {
        return false;
    }

    public getValueNames(): string {
        return this.valueNames;
    }

    public getDescription(): string {
        return this.description;
    }

    /**
    The option as written on the command line: `--name` or, for a toolkit
    native option, `-name`
    */
    public getSpelling(): string {
        if (this.toolkitNative) {
            return "-" + this.name;
        }
        return "--" + this.name;
    }

    public isToolkitNative(): boolean {
        return this.toolkitNative;
    }

    /**
    Makes the option native to the window system toolkit: written with a
    single dash. When `passToToolkit` is true, the parser also keeps the
    option and its values in the arguments it hands to the toolkit, which
    reads them itself (Xt, GLUT).
    */
    public setToolkitNative(passToToolkit: boolean): void {
        this.toolkitNative = true;
        this.passedToToolkit = passToToolkit;
    }

    public isPassedToToolkit(): boolean {
        return this.passedToToolkit;
    }

    public setPassedToToolkit(passToToolkit: boolean): void {
        this.passedToToolkit = passToToolkit;
    }

    public isGiven(): boolean {
        return this.given;
    }

    /**
    Whether the option appeared on the command line, its values valid or
    not (a required option given with a bad value is not reported missing)
    */
    public isPresent(): boolean {
        return this.present;
    }

    /**
    A required option must be given: the parser reports it as missing
    otherwise (unless its group does not apply), and the help writes
    "Required." in place of a default value
    */
    public setRequired(): void {
        this.required = true;
    }

    public isRequired(): boolean {
        return this.required;
    }

    /**
    Called by the parser with the values that follow the option; the optional
    ones that are missing get their implied text. On success the option
    becomes given.
    @return false, with an error in the diagnostics, when the values do
    not fit the option
    */
    public parse(values: readonly string[], count: number, diagnostics: CommandLineDiagnostics): boolean {
        this.present = true;
        if (count < this.minimumValueCount || count > this.valueCount) {
            this.reportValueError(
                diagnostics,
                "needs " +
                    this.valueCount +
                    " value" +
                    (this.valueCount === 1 ? "" : "s") +
                    " (" +
                    this.valueNames +
                    ")",
            );
            return false;
        }
        let complete = values;
        if (count < this.valueCount) {
            const missing = new Array<string>(this.valueCount - count).fill(this.impliedValue);
            complete = values.slice(0, count).concat(missing);
        }
        if (!this.parseValues(complete, diagnostics)) {
            return false;
        }
        this.given = true;
        return true;
    }

    /**
    A flag that can be negated answers to `--no-<name>` too
    */
    public isNegatable(): boolean {
        return false;
    }

    /**
    Called by the parser for `--no-<name>`; only negatable flags take it
    */
    public negate(): void {}

    /**
    @return true when the option has a value (given, or a default); an
    option without value is left out of `--print-configuration`
    */
    public hasValue(): boolean {
        return true;
    }

    /**
    Appends the default value as command line text; nothing when there is
    no default
    */
    public abstract appendDefaultValue(out: StringBuilder): void;

    /**
    Appends the current value as command line text (values separated by
    spaces)
    */
    public abstract appendCurrentValue(out: StringBuilder): void;

    /**
    How many times `--print-configuration` writes the option: once, except
    for an option that keeps the value of each time it is given
    */
    public getOccurrenceCount(): number {
        return 1;
    }

    /**
    Appends the value of one of the times that `--print-configuration`
    writes the option, from 0 to `getOccurrenceCount() - 1`
    */
    public appendOccurrence(_index: number, out: StringBuilder): void {
        this.appendCurrentValue(out);
    }

    /**
    Appends the lines that the help writes after the description (the
    choices of a choice option, a range); each line starts with `indent`
    and ends with a new line. With `markdown`, names are written as code.
    */
    public appendHelpDetails(_out: StringBuilder, _indent: string, _markdown: boolean): void {}

    /**
    Checks the declaration (a default value inside its range).
    @return an empty text when it is right, or the problem
    */
    public checkDeclaration(): string {
        return "";
    }

    /**
    Parses exactly `getValueCount()` values (`parse` checks the count)
    */
    protected abstract parseValues(values: readonly string[], diagnostics: CommandLineDiagnostics): boolean;
}
