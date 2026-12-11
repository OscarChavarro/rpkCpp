import { Double } from "../../../../java/lang/Double.js";
import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import { Vector2Dd } from "../linealAlgebra/Vector2Dd.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";
import { CommandLineValueParser } from "./CommandLineValueParser.js";

/**
An option with two numbers, a `Vector2Dd` (`--color-space-red X Y`),
optionally each inside an inclusive range
*/
export class Vector2DdOption extends CommandLineOption {
    private readonly defaultValue: Vector2Dd;
    private value: Vector2Dd;
    private ranged = false;
    private minimum = 0.0;
    private maximum = 0.0;

    public constructor(name: string, valueNames: string, description: string, defaultValue: Vector2Dd) {
        super(name, 2, valueNames, description);
        this.defaultValue = new Vector2Dd(defaultValue);
        this.value = new Vector2Dd(defaultValue);
    }

    private static appendValue(out: StringBuilder, vector: Vector2Dd): void {
        const components = [vector.x, vector.y];
        for (let i = 0; i < 2; i++) {
            if (i > 0) {
                out.append(" ");
            }
            out.append(Double.toString(components[i] ?? 0.0));
        }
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
        const components = [0.0, 0.0];
        const wrong = CommandLineValueParser.parseDoubles(values, 2, components);
        if (wrong >= 0) {
            this.reportValueError(diagnostics, "'" + (values[wrong] ?? "") + "' is not a number");
            return false;
        }
        for (let i = 0; this.ranged && i < 2; i++) {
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
        this.value = new Vector2Dd(components[0] ?? 0.0, components[1] ?? 0.0);
        return true;
    }

    /** A copy: a `Vector2Dd` is mutable */
    public getValue(): Vector2Dd {
        return new Vector2Dd(this.value);
    }

    public getDefaultValue(): Vector2Dd {
        return new Vector2Dd(this.defaultValue);
    }

    public override appendDefaultValue(out: StringBuilder): void {
        Vector2DdOption.appendValue(out, this.defaultValue);
    }

    public override appendCurrentValue(out: StringBuilder): void {
        Vector2DdOption.appendValue(out, this.value);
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
        const components = [this.defaultValue.x, this.defaultValue.y];
        for (let i = 0; this.ranged && i < 2; i++) {
            const component = components[i] ?? 0.0;
            if (component < this.minimum || component > this.maximum) {
                return "default value outside its range";
            }
        }
        return "";
    }
}
