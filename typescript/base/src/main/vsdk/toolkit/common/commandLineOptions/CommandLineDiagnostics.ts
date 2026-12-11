/**
The messages of a command line parse: errors (the program must not run) and
warnings (the program runs, the message tells the user that part of the
command line has no effect). Messages keep the order in which they were
found.
*/
export class CommandLineDiagnostics {
    public static readonly ERROR_MESSAGE = 0;
    public static readonly WARNING_MESSAGE = 1;

    private readonly messages: string[] = [];
    private readonly severities: number[] = [];
    private errorCount = 0;

    public addError(message: string): void {
        this.messages.push(message);
        this.severities.push(CommandLineDiagnostics.ERROR_MESSAGE);
        this.errorCount++;
    }

    public addWarning(message: string): void {
        this.messages.push(message);
        this.severities.push(CommandLineDiagnostics.WARNING_MESSAGE);
    }

    public size(): number {
        return this.messages.length;
    }

    public getMessage(index: number): string {
        return this.messages[index] ?? "";
    }

    public isError(index: number): boolean {
        return this.severities[index] === CommandLineDiagnostics.ERROR_MESSAGE;
    }

    public getErrorCount(): number {
        return this.errorCount;
    }

    public getWarningCount(): number {
        return this.size() - this.errorCount;
    }

    public hasErrors(): boolean {
        return this.errorCount > 0;
    }
}
