import { Double } from "../../../../java/lang/Double.js";
import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";
import { CommandLineValueParser } from "./CommandLineValueParser.js";

/**
An option with one `double` value, optionally inside an inclusive range.
Values are written as Java's `Double.toString` writes them, the shortest
text that reads back as the same number.
*/
export class DoubleOption extends CommandLineOption {
    private readonly defaultValue: number;
    private value: number;
    private ranged = false;
    private minimum = 0.0;
    private maximum = 0.0;
    private bounded = false;

    public constructor(name: string, valueName: string, description: string, defaultValue: number) {
        super(name, 1, valueName, description);
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    /**
    Values outside [minimum, maximum] are errors
    */
    public setRange(minimumValue: number, maximumValue: number): void {
        this.ranged = true;
        this.bounded = true;
        this.minimum = minimumValue;
        this.maximum = maximumValue;
    }

    /**
    Values below the minimum are errors (no maximum)
    */
    public setMinimum(minimumValue: number): void {
        this.ranged = true;
        this.bounded = false;
        this.minimum = minimumValue;
    }

    protected override parseValues(values: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const text = values[0] ?? "";
        const parsed = CommandLineValueParser.parseDouble(text);
        if (parsed === null) {
            this.reportValueError(diagnostics, "'" + text + "' is not a number");
            return false;
        }
        if (this.ranged && (parsed < this.minimum || (this.bounded && parsed > this.maximum))) {
            if (!this.bounded) {
                this.reportValueError(diagnostics, text + " is less than " + Double.toString(this.minimum));
                return false;
            }
            this.reportValueError(
                diagnostics,
                text + " is outside [" + Double.toString(this.minimum) + ", " + Double.toString(this.maximum) + "]",
            );
            return false;
        }
        this.value = parsed;
        return true;
    }

    public getValue(): number {
        return this.value;
    }

    public getDefaultValue(): number {
        return this.defaultValue;
    }

    public override appendDefaultValue(out: StringBuilder): void {
        out.append(Double.toString(this.defaultValue));
    }

    public override appendCurrentValue(out: StringBuilder): void {
        out.append(Double.toString(this.value));
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, _markdown: boolean): void {
        if (this.ranged) {
            out.append(indent);
            if (!this.bounded) {
                out.append("Minimum: " + Double.toString(this.minimum) + ".\n");
                return;
            }
            out.append("Range: " + Double.toString(this.minimum) + " to " + Double.toString(this.maximum) + ".\n");
        }
    }

    public override checkDeclaration(): string {
        if (this.ranged && (this.defaultValue < this.minimum || (this.bounded && this.defaultValue > this.maximum))) {
            return "default value outside its range";
        }
        return "";
    }
}
