/* ENUM WrlDiagnosticSeverity: move to WrlDiagnosticSeverity.java */

export enum WrlDiagnosticSeverity {
    WRL_WARNING,
    WRL_ERROR,
}

/**
A problem found while reading a VRML file: its severity, the line where it
was found (1 is the header) and a message. Readers report problems with
these instead of throwing.
*/
export class WrlDiagnostic {
    private severity!: WrlDiagnosticSeverity;

    private line!: number;

    private message!: string;

    public constructor();
    public constructor(inSeverity: WrlDiagnosticSeverity, inLine: number, inMessage: string);
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            this.construct0();
        } else {
            this.construct1(args[0] as WrlDiagnosticSeverity, args[1] as number, args[2] as string);
        }
    }

    private construct0(): void {
        this.severity = WrlDiagnosticSeverity.WRL_ERROR;
        this.line = 0;
        this.message = "";
    }

    private construct1(inSeverity: WrlDiagnosticSeverity, inLine: number, inMessage: string): void {
        this.severity = inSeverity;
        this.line = inLine;
        this.message = inMessage;
    }

    public getSeverity(): WrlDiagnosticSeverity {
        return this.severity;
    }

    public isError(): boolean {
        return this.severity === WrlDiagnosticSeverity.WRL_ERROR;
    }

    public getLine(): number {
        return this.line;
    }

    public getMessage(): string {
        return this.message;
    }

    /**
    "line 12: error: message"
    */
    public toString(): string {
        return (
            String("line ") +
            String(this.line) +
            (this.severity === WrlDiagnosticSeverity.WRL_ERROR ? ": error: " : ": warning: ") +
            this.message
        );
    }
}
