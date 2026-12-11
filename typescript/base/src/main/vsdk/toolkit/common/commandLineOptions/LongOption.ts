import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";
import { CommandLineValueParser } from "./CommandLineValueParser.js";

/**
An option with one `long` value (a `bigint`, as `java/lang/Long`), optionally inside an inclusive range
*/
export class LongOption extends CommandLineOption {
    private readonly defaultValue: bigint;
    private value: bigint;
    private ranged = false;
    private minimum = 0n;
    private maximum = 0n;
    private bounded = false;

    public constructor(name: string, valueName: string, description: string, defaultValue: bigint) {
        super(name, 1, valueName, description);
        this.defaultValue = defaultValue;
        this.value = this.defaultValue;
    }

    /**
    Values outside [minimum, maximum] are errors
    */
    public setRange(minimumValue: bigint, maximumValue: bigint): void {
        this.ranged = true;
        this.bounded = true;
        this.minimum = minimumValue;
        this.maximum = maximumValue;
    }

    /**
    Values below the minimum are errors (no maximum)
    */
    public setMinimum(minimumValue: bigint): void {
        this.ranged = true;
        this.bounded = false;
        this.minimum = minimumValue;
    }

    protected override parseValues(values: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const text = values[0] ?? "";
        const parsed = CommandLineValueParser.parseLong(text);
        if (parsed === null) {
            this.reportValueError(diagnostics, "'" + text + "' is not an integer");
            return false;
        }
        if (this.ranged && (parsed < this.minimum || (this.bounded && parsed > this.maximum))) {
            if (!this.bounded) {
                this.reportValueError(diagnostics, text + " is less than " + this.minimum);
                return false;
            }
            this.reportValueError(diagnostics, text + " is outside [" + this.minimum + ", " + this.maximum + "]");
            return false;
        }
        this.value = parsed;
        return true;
    }

    public getValue(): bigint {
        return this.value;
    }

    public getDefaultValue(): bigint {
        return this.defaultValue;
    }

    public override appendDefaultValue(out: StringBuilder): void {
        out.append(String(this.defaultValue));
    }

    public override appendCurrentValue(out: StringBuilder): void {
        out.append(String(this.value));
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, _markdown: boolean): void {
        if (this.ranged) {
            out.append(indent);
            if (!this.bounded) {
                out.append("Minimum: " + this.minimum + ".\n");
                return;
            }
            out.append("Range: " + this.minimum + " to " + this.maximum + ".\n");
        }
    }

    public override checkDeclaration(): string {
        if (this.ranged && (this.defaultValue < this.minimum || (this.bounded && this.defaultValue > this.maximum))) {
            return "default value outside its range";
        }
        return "";
    }
}
