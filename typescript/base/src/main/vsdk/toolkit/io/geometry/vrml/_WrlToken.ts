import { _WrlTokenKind } from "./_WrlTokenKind.js";

export class _WrlToken {
    private kind!: _WrlTokenKind;

    private text!: string;

    private line!: number;

    public constructor();
    public constructor(inKind: _WrlTokenKind, inText: string, inLine: number);
    public constructor(...args: unknown[]) {
        if (args.length === 0) {
            this.construct0();
        } else {
            this.construct1(args[0] as _WrlTokenKind, args[1] as string, args[2] as number);
        }
    }

    private construct0(): void {
        this.kind = _WrlTokenKind.WRL_TOKEN_END;
        this.text = "";
        this.line = 0;
    }

    private construct1(inKind: _WrlTokenKind, inText: string, inLine: number): void {
        this.kind = inKind;
        this.text = inText;
        this.line = inLine;
    }

    public getKind(): _WrlTokenKind {
        return this.kind;
    }

    public getText(): string {
        return this.text;
    }

    public getLine(): number {
        return this.line;
    }

    /**
    A word or a symbol with exactly that text (never a string)
    */
    public is(wordOrSymbol: string): boolean {
        return (
            (this.kind === _WrlTokenKind.WRL_TOKEN_WORD || this.kind === _WrlTokenKind.WRL_TOKEN_SYMBOL) &&
            this.text === wordOrSymbol
        );
    }
}
