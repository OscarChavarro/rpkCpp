import { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";

/**
What a `CommandLineParser` found besides the option values: the status,
the diagnostics, the operands, and the arguments kept for a window system
toolkit (unknown options under the `KEEP_UNKNOWN_OPTIONS` policy, and the
toolkit native options passed to the toolkit).
*/
export class CommandLineParseResult {
    /// The program runs (there may be warnings)
    public static readonly OK = 0;
    /// `--help` was given: the program prints the help and exits 0
    public static readonly HELP_REQUESTED = 1;
    /// `--print-configuration` was given: the program prints it and exits 0
    public static readonly CONFIGURATION_REQUESTED = 2;
    /// The command line has errors: the program reports them and exits 2
    public static readonly ERROR_FOUND = 3;

    private status = CommandLineParseResult.OK;
    private readonly diagnostics = new CommandLineDiagnostics();
    private readonly operands: string[] = [];
    private readonly keptArguments: string[] = [];
    private readonly keptArgumentIndices: number[] = [];

    public getStatus(): number {
        return this.status;
    }

    public setStatus(newStatus: number): void {
        this.status = newStatus;
    }

    public getDiagnostics(): CommandLineDiagnostics {
        return this.diagnostics;
    }

    public getOperandCount(): number {
        return this.operands.length;
    }

    public getOperand(index: number): string {
        return this.operands[index] ?? "";
    }

    public addOperand(operand: string): void {
        this.operands.push(operand);
    }

    public getKeptArgumentCount(): number {
        return this.keptArguments.length;
    }

    public getKeptArgument(index: number): string {
        return this.keptArguments[index] ?? "";
    }

    /**
    @param argumentIndex index of the argument in `argv`, or -1 when the
    arguments did not come from `argv`
    */
    public addKeptArgument(argument: string, argumentIndex: number): void {
        this.keptArguments.push(argument);
        this.keptArgumentIndices.push(argumentIndex);
    }

    /**
    Leaves in `argv` the program name and the kept arguments, in their
    order, for a toolkit that reads its options from `argv`; `argv` must be
    the array that was parsed (`CommandLineParser.parseArgv`), and its
    length becomes the number of arguments left.
    */
    public writeRemainingArguments(argv: string[]): void {
        let count = 1;
        for (const index of this.keptArgumentIndices) {
            if (index > 0 && index < argv.length) {
                // Indices grow, so the copy never overwrites an argument still to be moved
                argv[count] = argv[index] ?? "";
                count++;
            }
        }
        argv.length = Math.min(count, argv.length);
    }
}
