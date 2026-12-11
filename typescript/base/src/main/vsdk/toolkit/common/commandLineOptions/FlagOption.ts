import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
A boolean option without value: `--name` makes it true. A negatable flag
also answers to `--no-name`, which makes it false (for a flag whose default
is true, or that a script may need to set to false explicitly).
*/
export class FlagOption extends CommandLineOption {
    private readonly defaultValue: boolean;
    private value: boolean;
    private readonly negatable: boolean;

    public constructor(name: string, description: string, defaultValue: boolean, negatable: boolean) {
        super(name, 0, "", description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
        this.negatable = negatable;
    }

    protected override parseValues(_values: readonly string[], _diagnostics: CommandLineDiagnostics): boolean {
        this.value = true;
        return true;
    }

    public getValue(): boolean {
        return this.value;
    }

    public getDefaultValue(): boolean {
        return this.defaultValue;
    }

    public override isNegatable(): boolean {
        return this.negatable;
    }

    public override negate(): void {
        this.value = false;
        this.markGiven();
    }

    /**
    A flag has no value text: the help says whether it is on by default
    */
    public override appendDefaultValue(out: StringBuilder): void {
        out.append(this.defaultValue ? "on" : "off");
    }

    public override appendCurrentValue(out: StringBuilder): void {
        out.append(this.value ? "on" : "off");
    }
}
