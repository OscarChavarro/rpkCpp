import { Double } from "../../../../java/lang/Double.js";
import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import { ColorRgb } from "../color/ColorRgb.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";
import { CommandLineValueParser } from "./CommandLineValueParser.js";

/**
An option with three numbers, a `ColorRgb` (`--background-color R G B`),
optionally each inside an inclusive range (usually [0, 1])
*/
export class ColorRgbOption extends CommandLineOption {
    private readonly defaultValue: ColorRgb;
    private value: ColorRgb;
    private readonly withDefault: boolean;
    private ranged = false;
    private minimum = 0.0;
    private maximum = 0.0;

    /**
    @param defaultValue the default color, or null for an option without a
    default value: it has a value only when given
    */
    public constructor(name: string, valueNames: string, description: string, defaultValue: ColorRgb | null = null) {
        super(name, 3, valueNames, description);
        this.withDefault = defaultValue !== null;
        this.defaultValue = defaultValue ?? new ColorRgb(0.0, 0.0, 0.0);
        this.value = this.defaultValue;
    }

    private static appendValue(out: StringBuilder, vector: ColorRgb): void {
        const components = [vector.getR(), vector.getG(), vector.getB()];
        for (let i = 0; i < 3; i++) {
            if (i > 0) {
                out.append(" ");
            }
            out.append(Double.toString(components[i] ?? 0.0));
        }
    }

    public override hasValue(): boolean {
        return this.withDefault || this.isGiven();
    }

    /**
    Components outside [minimum, maximum] are errors
    */
    public setRange(minimumValue: number, maximumValue: number): void {
        this.ranged = true;
        this.minimum = minimumValue;
        this.maximum = maximumValue;
    }

    protected override parseValues(values: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const components = [0.0, 0.0, 0.0];
        const wrong = CommandLineValueParser.parseDoubles(values, 3, components);
        if (wrong >= 0) {
            this.reportValueError(diagnostics, "'" + (values[wrong] ?? "") + "' is not a number");
            return false;
        }
        for (let i = 0; this.ranged && i < 3; i++) {
            const component = components[i] ?? 0.0;
            if (component < this.minimum || component > this.maximum) {
                this.reportValueError(
                    diagnostics,
                    (values[i] ?? "") +
                        " is outside [" +
                        Double.toString(this.minimum) +
                        ", " +
                        Double.toString(this.maximum) +
                        "]",
                );
                return false;
            }
        }
        this.value = new ColorRgb(components[0] ?? 0.0, components[1] ?? 0.0, components[2] ?? 0.0);
        return true;
    }

    /** The color is immutable: it is returned as it is */
    public getValue(): ColorRgb {
        return this.value;
    }

    public getDefaultValue(): ColorRgb {
        return this.defaultValue;
    }

    public override appendDefaultValue(out: StringBuilder): void {
        if (this.withDefault) {
            ColorRgbOption.appendValue(out, this.defaultValue);
        }
    }

    public override appendCurrentValue(out: StringBuilder): void {
        ColorRgbOption.appendValue(out, this.value);
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, _markdown: boolean): void {
        if (this.ranged) {
            out.append(
                indent +
                    "Range of each value: " +
                    Double.toString(this.minimum) +
                    " to " +
                    Double.toString(this.maximum) +
                    ".\n",
            );
        }
    }

    public override checkDeclaration(): string {
        const components = [this.defaultValue.getR(), this.defaultValue.getG(), this.defaultValue.getB()];
        for (let i = 0; this.withDefault && this.ranged && i < 3; i++) {
            const component = components[i] ?? 0.0;
            if (component < this.minimum || component > this.maximum) {
                return "default value outside its range";
            }
        }
        return "";
    }
}
