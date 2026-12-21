import { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import { platformErrorPrint, platformPrint } from "../../../../java/lang/_PlatformConsole.js";
import { platformSetProperty } from "../../../../java/lang/_PlatformProperties.js";
import { Logger } from "../logging/Logger.js";
import { CommandLineHelpFormatter } from "./CommandLineHelpFormatter.js";
import type { CommandLineOption } from "./CommandLineOption.js";
import type { CommandLineOptionGroup } from "./CommandLineOptionGroup.js";
import { CommandLineParseResult } from "./CommandLineParseResult.js";
import { CommandLineStandardOptions } from "./CommandLineStandardOptions.js";
import { CommandLineValueParser } from "./CommandLineValueParser.js";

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
export class CommandLineParser {
    /// An unknown option is an error
    public static readonly REJECT_UNKNOWN_OPTIONS = 0;
    /// Unknown options are kept for a window system toolkit (and, when the
    /// program takes no operands, the other arguments too, as they may be
    /// values of the toolkit's options)
    public static readonly KEEP_UNKNOWN_OPTIONS = 1;
    /// An unknown option is a warning, and the program goes on without it
    public static readonly WARN_ABOUT_UNKNOWN_OPTIONS = 2;
    /// The last time that an option is given wins
    public static readonly LAST_OCCURRENCE_WINS = 0;
    /// The first time that an option is given wins, and the others are
    /// ignored, with a warning for the ones that have a value
    public static readonly FIRST_OCCURRENCE_WINS = 1;
    /// Maximum number of operands without limit
    public static readonly UNLIMITED_OPERANDS = -1;
    /// Largest number of values an option may take
    public static readonly MAXIMUM_VALUE_COUNT = 8;
    public static readonly EXIT_CODE_SUCCESS = 0;
    public static readonly EXIT_CODE_USAGE_ERROR = 2;

    private readonly programName: string;
    private readonly operandsUsage: string;
    private description = "";
    private readonly standardOptions = new CommandLineStandardOptions();
    private readonly groups: CommandLineOptionGroup[] = [];
    private minimumOperands = 0;
    private maximumOperands = 0;
    private unknownOptionPolicy = CommandLineParser.REJECT_UNKNOWN_OPTIONS;
    private repetitionPolicy = CommandLineParser.LAST_OCCURRENCE_WINS;
    private caseInsensitiveNames = false;
    private systemPropertiesEnabled = false;

    /**
    @param programName the name the help and the messages use
    @param operandsUsage the operands in the usage line, as
    `[options] SCENE.mgf`
    */
    public constructor(programName: string, operandsUsage: string | null) {
        this.programName = programName;
        this.operandsUsage = operandsUsage ?? "";
        this.groups.push(this.standardOptions);
    }

    /**
    A paragraph that the help writes below the usage line
    */
    public setDescription(text: string): void {
        this.description = text;
    }

    /**
    The number of operands the program takes, `maximum` may be
    `UNLIMITED_OPERANDS` (by default the program takes none)
    */
    public setOperandCount(minimum: number, maximum: number): void {
        this.minimumOperands = minimum;
        this.maximumOperands = maximum;
    }

    public setUnknownOptionPolicy(policy: number): void {
        this.unknownOptionPolicy = policy;
    }

    /**
    What happens with an option given several times (by default, the last
    one wins): `LAST_OCCURRENCE_WINS` or `FIRST_OCCURRENCE_WINS`
    */
    public setRepetitionPolicy(policy: number): void {
        this.repetitionPolicy = policy;
    }

    /**
    Takes the names of the options in upper or lower case, as `-WIDTH` for
    `-width`; one letter names stay exact. Called before `addGroup`.
    */
    public enableCaseInsensitiveNames(): void {
        this.caseInsensitiveNames = true;
    }

    public enablePrintConfiguration(): void {
        this.standardOptions.enablePrintConfiguration();
    }

    /**
    Takes `-Dkey=value` arguments as Java system properties (the table of
    `java/lang/System.getProperty`)
    */
    public enableSystemProperties(): void {
        this.systemPropertiesEnabled = true;
    }

    public getProgramName(): string {
        return this.programName;
    }

    public getOperandsUsage(): string {
        return this.operandsUsage;
    }

    public getDescription(): string {
        return this.description;
    }

    /**
    The groups, the standard options (`--help`) first
    */
    public getGroupCount(): number {
        return this.groups.length;
    }

    public getGroup(index: number): CommandLineOptionGroup {
        const group = this.groups[index];
        if (group === undefined) {
            throw new RangeError("group index " + index + " outside the parser '" + this.programName + "'");
        }
        return group;
    }

    private haveSameName(a: string, b: string): boolean {
        return this.caseInsensitiveNames ? a.toLowerCase() === b.toLowerCase() : a === b;
    }

    /**
    Whether two options are written the same way: the same name, the same
    letter, or the letter of one and the one letter name of the other
    */
    private clash(a: CommandLineOption, b: CommandLineOption): boolean {
        if (this.haveSameName(a.getSpelling(), b.getSpelling())) {
            return true;
        }
        if (
            a.getShortName() !== "" &&
            (a.getShortName() === b.getShortName() || b.getSpelling() === "-" + a.getShortName())
        ) {
            return true;
        }
        return b.getShortName() !== "" && a.getSpelling() === "-" + b.getShortName();
    }

    private findLongOption(name: string): CommandLineOption | null {
        for (const group of this.groups) {
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                if (!option.isToolkitNative() && this.haveSameName(option.getName(), name)) {
                    return option;
                }
            }
        }
        return null;
    }

    private findNativeOption(name: string): CommandLineOption | null {
        for (const group of this.groups) {
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                if (option.isToolkitNative() && this.haveSameName(option.getName(), name)) {
                    return option;
                }
            }
        }
        return null;
    }

    private findShortOption(letter: string): CommandLineOption | null {
        for (const group of this.groups) {
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                if (option.getShortName() !== "" && option.getShortName() === letter) {
                    return option;
                }
            }
        }
        return null;
    }

    /**
    The option of an argument with a single dash: a letter (`-o`), or the
    name of a native option (`-geometry`, `-2`)
    */
    private findSingleDashOption(argument: string): CommandLineOption | null {
        const option = argument.length === 2 ? this.findShortOption(argument.charAt(1)) : null;
        return option ?? this.findNativeOption(argument.substring(1));
    }

    private checkOptionDeclaration(option: CommandLineOption): void {
        const problem = option.checkDeclaration();
        if (problem.length > 0) {
            Logger.reportMessage(
                this,
                Logger.FATAL_ERROR,
                "addGroup",
                "option '" + option.getSpelling() + "': " + problem,
            );
        }
        if (option.getValueCount() > CommandLineParser.MAXIMUM_VALUE_COUNT) {
            Logger.reportMessage(
                this,
                Logger.FATAL_ERROR,
                "addGroup",
                "option '" + option.getSpelling() + "' takes too many values",
            );
        }
        if (option.getMinimumValueCount() < 0 || option.getMinimumValueCount() > option.getValueCount()) {
            Logger.reportMessage(
                this,
                Logger.FATAL_ERROR,
                "addGroup",
                "option '" + option.getSpelling() + "' has a wrong number of optional values",
            );
        }
        let duplicated = false;
        for (const group of this.groups) {
            for (let i = 0; i < group.getOptionCount() && !duplicated; i++) {
                duplicated = this.clash(option, group.getOption(i));
            }
        }
        if (duplicated) {
            Logger.reportMessage(
                this,
                Logger.FATAL_ERROR,
                "addGroup",
                "option '" + option.getSpelling() + "' declared twice",
            );
        }
    }

    /**
    Registers a group (not owned). Two options with the same name, or a
    declaration that is wrong (`CommandLineOption.checkDeclaration`), are
    programming errors, reported through `Logger` as fatal errors.
    */
    public addGroup(group: CommandLineOptionGroup): void {
        if (this.groups.includes(group)) {
            Logger.reportMessage(
                this,
                Logger.FATAL_ERROR,
                "addGroup",
                "group '" + group.getName() + "' registered twice",
            );
            return;
        }
        for (let i = 0; i < group.getOptionCount(); i++) {
            this.checkOptionDeclaration(group.getOption(i));
            // Two options of the same group with the same name
            for (let j = 0; j < i; j++) {
                const a = group.getOption(i);
                const b = group.getOption(j);
                if (this.clash(a, b)) {
                    Logger.reportMessage(
                        this,
                        Logger.FATAL_ERROR,
                        "addGroup",
                        "option '" + a.getSpelling() + "' declared twice",
                    );
                }
            }
        }
        this.groups.push(group);
    }

    /**
    Levenshtein distance between two texts
    */
    private static editDistance(a: string, b: string): number {
        const n = a.length;
        const m = b.length;
        let previous: number[] = new Array<number>(m + 1).fill(0);
        let current: number[] = new Array<number>(m + 1).fill(0);
        for (let j = 0; j <= m; j++) {
            previous[j] = j;
        }
        for (let i = 1; i <= n; i++) {
            current[0] = i;
            for (let j = 1; j <= m; j++) {
                const substitution = (previous[j - 1] ?? 0) + (a.charAt(i - 1) === b.charAt(j - 1) ? 0 : 1);
                const deletion = (previous[j] ?? 0) + 1;
                const insertion = (current[j - 1] ?? 0) + 1;
                let best = substitution < deletion ? substitution : deletion;
                if (insertion < best) {
                    best = insertion;
                }
                current[j] = best;
            }
            const swap = previous;
            previous = current;
            current = swap;
        }
        return previous[m] ?? 0;
    }

    /**
    @return the spelling of the registered option nearest to `spelling`, or an
    empty text when none is near enough to be a likely typing error
    */
    private nearestSpelling(spelling: string): string {
        let best = "";
        let bestDistance = Math.trunc(spelling.length / 3);
        if (bestDistance < 2) {
            bestDistance = 2;
        }
        bestDistance++;
        for (const group of this.groups) {
            for (let i = 0; i < group.getOptionCount(); i++) {
                const candidate = group.getOption(i).getSpelling();
                const distance = CommandLineParser.editDistance(spelling, candidate);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = candidate;
                }
            }
        }
        return best;
    }

    /**
    A negative number (`-5`, `-.5`) is an operand or a value, not an option
    */
    private static looksLikeNumber(text: string): boolean {
        if (text.length < 2 || text.charAt(0) !== "-") {
            return false;
        }
        const c = text.charAt(1);
        return (c >= "0" && c <= "9") || c === ".";
    }

    /**
    Whether the argument is an option, known or not, and not a value: a dash
    and a name, and not a number, unless a native option has that name (`-2`)
    */
    private looksLikeOption(argument: string): boolean {
        if (argument.length < 2 || argument.charAt(0) !== "-") {
            return false;
        }
        return !CommandLineParser.looksLikeNumber(argument) || this.findSingleDashOption(argument) !== null;
    }

    private keepOrReject(argument: string, argumentIndex: number, result: CommandLineParseResult): void {
        if (this.unknownOptionPolicy === CommandLineParser.KEEP_UNKNOWN_OPTIONS) {
            result.addKeptArgument(argument, argumentIndex);
            return;
        }
        let name = argument;
        const equals = argument.indexOf("=");
        if (equals > 0) {
            name = argument.substring(0, equals);
        }
        let message = "unknown option '" + name + "'";
        const suggestion = this.nearestSpelling(name);
        if (suggestion.length > 0) {
            message = message + "; did you mean '" + suggestion + "'?";
        }
        if (this.unknownOptionPolicy === CommandLineParser.WARN_ABOUT_UNKNOWN_OPTIONS) {
            result.getDiagnostics().addWarning(message);
        } else {
            result.getDiagnostics().addError(message);
        }
    }

    private addOperand(argument: string, argumentIndex: number, result: CommandLineParseResult): void {
        if (this.unknownOptionPolicy === CommandLineParser.KEEP_UNKNOWN_OPTIONS && this.maximumOperands === 0) {
            result.addKeptArgument(argument, argumentIndex);
            return;
        }
        result.addOperand(argument);
    }

    /**
    Adds the option to the ones `taken` in this parse.
    @return true when it was there and only the first time counts
    */
    private isIgnoredRepetition(
        option: CommandLineOption,
        taken: CommandLineOption[],
        result: CommandLineParseResult,
    ): boolean {
        if (this.repetitionPolicy !== CommandLineParser.FIRST_OCCURRENCE_WINS) {
            return false;
        }
        if (taken.includes(option)) {
            if (option.getValueCount() > 0 || option.isNegatable()) {
                result
                    .getDiagnostics()
                    .addWarning(
                        "option '" + option.getSpelling() + "' is given several times: only the first one counts",
                    );
            }
            return true;
        }
        taken.push(option);
        return false;
    }

    /**
    Gives the option the values that follow it at `position`: the ones it
    needs, and the optional ones up to the next option.
    @return the number of arguments taken
    */
    private takeValues(
        option: CommandLineOption,
        args: readonly string[],
        argumentIndices: readonly number[],
        position: number,
        taken: CommandLineOption[],
        result: CommandLineParseResult,
    ): number {
        const minimum = option.getMinimumValueCount();
        const spelling = args[position] ?? "";
        if (position + minimum >= args.length) {
            result
                .getDiagnostics()
                .addError(
                    "option '" +
                        spelling +
                        "' needs " +
                        (minimum < option.getValueCount() ? "at least " : "") +
                        minimum +
                        " value" +
                        (minimum === 1 ? "" : "s") +
                        " (" +
                        option.getValueNames() +
                        ")",
                );
            return args.length - position - 1;
        }
        let count = minimum;
        while (
            count < option.getValueCount() &&
            position + count + 1 < args.length &&
            !this.looksLikeOption(args[position + count + 1] ?? "")
        ) {
            count++;
        }
        const ignored = this.isIgnoredRepetition(option, taken, result);
        if (!ignored) {
            const values = args.slice(position + 1, position + 1 + count);
            option.parse(values, count, result.getDiagnostics());
        }
        while (
            option.isOpenEnded() &&
            position + count + 1 < args.length &&
            !this.looksLikeOption(args[position + count + 1] ?? "")
        ) {
            count++;
            if (!ignored) {
                option.parse([args[position + count] ?? ""], 1, result.getDiagnostics());
            }
        }
        if (option.isPassedToToolkit()) {
            for (let k = 0; k <= count; k++) {
                result.addKeptArgument(args[position + k] ?? "", argumentIndices[position + k] ?? -1);
            }
        }
        return count;
    }

    /**
    Gives the option the values written after `=`: the whole text for one
    value, the pieces between commas for several
    */
    private takeAttachedValues(option: CommandLineOption, text: string, result: CommandLineParseResult): void {
        const count = option.getValueCount();
        if (count === 0) {
            result.getDiagnostics().addError("option '" + option.getSpelling() + "' takes no value");
            return;
        }
        const values = count === 1 ? [text] : CommandLineValueParser.splitAtCommas(text);
        if (values.length < option.getMinimumValueCount() || values.length > count) {
            result
                .getDiagnostics()
                .addError(
                    "option '" +
                        option.getSpelling() +
                        "' needs " +
                        count +
                        " values separated by commas (" +
                        option.getValueNames() +
                        ")",
                );
            return;
        }
        option.parse(values, values.length, result.getDiagnostics());
    }

    private parseArguments(
        args: readonly string[],
        argumentIndices: readonly number[],
        result: CommandLineParseResult,
    ): void {
        let optionsEnded = false;
        const taken: CommandLineOption[] = [];
        for (let i = 0; i < args.length; i++) {
            const argument = args[i] ?? "";
            const argumentIndex = argumentIndices[i] ?? -1;
            if (optionsEnded) {
                this.addOperand(argument, argumentIndex, result);
                continue;
            }
            if (argument === "--") {
                optionsEnded = true;
                continue;
            }
            if (argument.startsWith("--")) {
                const body = argument.substring(2);
                const equals = body.indexOf("=");
                const name = equals < 0 ? body : body.substring(0, equals);
                const option = this.findLongOption(name);
                if (option === null && name.length > 3 && this.haveSameName(name.substring(0, 3), "no-")) {
                    const negatable = this.findLongOption(name.substring(3));
                    if (negatable !== null && negatable.isNegatable()) {
                        if (equals >= 0) {
                            result.getDiagnostics().addError("option '--" + name + "' takes no value");
                        } else if (!this.isIgnoredRepetition(negatable, taken, result)) {
                            negatable.negate();
                        }
                        continue;
                    }
                }
                if (option === null) {
                    this.keepOrReject(argument, argumentIndex, result);
                    continue;
                }
                if (equals >= 0) {
                    if (!this.isIgnoredRepetition(option, taken, result)) {
                        this.takeAttachedValues(option, body.substring(equals + 1), result);
                    }
                } else if (option.getValueCount() === 0) {
                    if (!this.isIgnoredRepetition(option, taken, result)) {
                        option.parse([], 0, result.getDiagnostics());
                    }
                } else {
                    i += this.takeValues(option, args, argumentIndices, i, taken, result);
                }
                continue;
            }
            if (this.looksLikeOption(argument)) {
                if (this.systemPropertiesEnabled && argument.startsWith("-D") && argument.length > 2) {
                    const definition = argument.substring(2);
                    const equals = definition.indexOf("=");
                    if (equals < 0) {
                        platformSetProperty(definition, "true");
                    } else {
                        platformSetProperty(definition.substring(0, equals), definition.substring(equals + 1));
                    }
                    continue;
                }
                const option = this.findSingleDashOption(argument);
                if (option === null) {
                    this.keepOrReject(argument, argumentIndex, result);
                    continue;
                }
                if (option.getValueCount() === 0) {
                    if (!this.isIgnoredRepetition(option, taken, result)) {
                        option.parse([], 0, result.getDiagnostics());
                    }
                    if (option.isPassedToToolkit()) {
                        result.addKeptArgument(argument, argumentIndex);
                    }
                } else {
                    i += this.takeValues(option, args, argumentIndices, i, taken, result);
                }
                continue;
            }
            this.addOperand(argument, argumentIndex, result);
        }
    }

    /**
    Required options missing from the groups that apply are errors; options
    of a group whose requirement is not met have no effect: a warning for each
    one given
    */
    private checkRequirements(result: CommandLineParseResult): void {
        for (const group of this.groups) {
            if (group.isApplicable()) {
                for (let i = 0; i < group.getOptionCount(); i++) {
                    const option = group.getOption(i);
                    if (option.isRequired() && !option.isPresent()) {
                        result.getDiagnostics().addError("missing required option '" + option.getSpelling() + "'");
                    }
                }
                continue;
            }
            const selector = group.getRequirementSelector();
            if (selector === null) {
                continue;
            }
            const required = selector.getChoiceName(group.getRequirementValue());
            for (let i = 0; i < group.getOptionCount(); i++) {
                const option = group.getOption(i);
                if (option.isGiven()) {
                    result
                        .getDiagnostics()
                        .addWarning(
                            "option '" +
                                option.getSpelling() +
                                "' has no effect: it applies only with " +
                                selector.getSpelling() +
                                " " +
                                (required ?? ""),
                        );
                }
            }
        }
    }

    private parseList(args: readonly string[], argumentIndices: readonly number[]): CommandLineParseResult {
        const result = new CommandLineParseResult();
        this.parseArguments(args, argumentIndices, result);
        if (result.getOperandCount() < this.minimumOperands) {
            result
                .getDiagnostics()
                .addError("missing operand (usage: " + this.programName + " " + this.operandsUsage + ")");
        } else if (
            this.maximumOperands !== CommandLineParser.UNLIMITED_OPERANDS &&
            result.getOperandCount() > this.maximumOperands
        ) {
            result.getDiagnostics().addError("unexpected operand '" + result.getOperand(this.maximumOperands) + "'");
        }
        this.checkRequirements(result);
        if (this.standardOptions.isHelpRequested()) {
            result.setStatus(CommandLineParseResult.HELP_REQUESTED);
        } else if (result.getDiagnostics().hasErrors()) {
            result.setStatus(CommandLineParseResult.ERROR_FOUND);
        } else if (this.standardOptions.isConfigurationRequested()) {
            result.setStatus(CommandLineParseResult.CONFIGURATION_REQUESTED);
        } else {
            result.setStatus(CommandLineParseResult.OK);
        }
        return result;
    }

    /**
    Parses a list of arguments that does not hold the program name (in
    Node, `process.argv.slice(2)`)
    */
    public parse(args: readonly string[]): CommandLineParseResult {
        const indices = args.map(() => -1);
        return this.parseList(args, indices);
    }

    /**
    Parses `argv[1]` to `argv[argv.length - 1]` (`argv[0]` is the program),
    as the C++ `parse(argc, argv)`: the kept arguments can be written back
    with `CommandLineParseResult.writeRemainingArguments`
    */
    public parseArgv(argv: readonly string[]): CommandLineParseResult {
        const args: string[] = [];
        const indices: number[] = [];
        for (let i = 1; i < argv.length; i++) {
            args.push(argv[i] ?? "");
            indices.push(i);
        }
        return this.parseList(args, indices);
    }

    /**
    Prints what the result asks for: the help or the configuration to the
    standard output (exit code 0), or the errors and a hint to standard
    error (exit code 2); the warnings otherwise. The texts go through the
    platform console of the java layer (`System.out` and `System.err` write
    there too), so that a program that keeps its own `java/lang/System`, as
    RenderPark, can take the framework.
    @return the exit code when the program must exit now, or null when it
    goes on
    */
    public static reportOutcome(parser: CommandLineParser, result: CommandLineParseResult): number | null {
        const diagnostics = result.getDiagnostics();
        const text = new StringBuilder();
        switch (result.getStatus()) {
            case CommandLineParseResult.HELP_REQUESTED:
                CommandLineHelpFormatter.appendHelp(parser, text);
                platformPrint(text.toString());
                return CommandLineParser.EXIT_CODE_SUCCESS;
            case CommandLineParseResult.CONFIGURATION_REQUESTED:
                CommandLineHelpFormatter.appendConfiguration(parser, result, text);
                platformPrint(text.toString());
                return CommandLineParser.EXIT_CODE_SUCCESS;
            default:
                break;
        }
        for (let i = 0; i < diagnostics.size(); i++) {
            platformErrorPrint(
                parser.getProgramName() +
                    ": " +
                    (diagnostics.isError(i) ? "error" : "warning") +
                    ": " +
                    diagnostics.getMessage(i) +
                    "\n",
            );
        }
        if (result.getStatus() === CommandLineParseResult.ERROR_FOUND) {
            platformErrorPrint("Try '" + parser.getProgramName() + " --help'.\n");
            return CommandLineParser.EXIT_CODE_USAGE_ERROR;
        }
        return null;
    }
}
