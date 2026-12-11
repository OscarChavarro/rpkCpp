import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option with one text value. Without a default (`null`), the option
has no value until it is given.
*/
export class StringOption extends CommandLineOption {
    private readonly withDefault: boolean;
    private readonly defaultValue: string;
    private value: string;

    public constructor(name: string, valueName: string, description: string, defaultValue: string | null) {
        super(name, 1, valueName, description);
        this.withDefault = defaultValue !== null;
        this.defaultValue = defaultValue ?? "";
        this.value = defaultValue ?? "";
    }

    protected override parseValues(values: readonly string[], _diagnostics: CommandLineDiagnostics): boolean {
        this.value = values[0] ?? "";
        return true;
    }

    public getValue(): string {
        return this.value;
    }

    public hasDefaultValue(): boolean {
        return this.withDefault;
    }

    public override hasValue(): boolean {
        return this.withDefault || this.isGiven();
    }

    public override appendDefaultValue(out: StringBuilder): void {
        if (this.withDefault) {
            out.append(this.defaultValue);
        }
    }

    public override appendCurrentValue(out: StringBuilder): void {
        out.append(this.value);
    }
}
