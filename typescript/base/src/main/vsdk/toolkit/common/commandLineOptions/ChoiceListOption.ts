import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineChoice } from "./CommandLineChoice.js";
import { CommandLineChoiceTable } from "./CommandLineChoiceTable.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option whose value is a comma separated list of choices
(`--with lights,shadows`). The default is the empty list; a choice may not
appear twice. The values are the `value`s of the chosen choices, in the
order given.
*/
export class ChoiceListOption extends CommandLineOption {
    private readonly choices: readonly CommandLineChoice[];
    private values: number[] = [];

    public constructor(name: string, valueName: string, description: string, choices: readonly CommandLineChoice[]) {
        super(name, 1, valueName, description);
        this.choices = choices;
    }

    private findChoice(name: string): number {
        for (let i = 0; i < this.choices.length; i++) {
            if (name === this.choices[i]?.getName()) {
                return i;
            }
        }
        return -1;
    }

    protected override parseValues(texts: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const parsed: number[] = [];
        const text = texts[0] ?? "";
        let begin = 0;
        while (begin <= text.length) {
            let comma = text.indexOf(",", begin);
            if (comma < 0) {
                comma = text.length;
            }
            const name = text.substring(begin, comma);
            const choice = this.choices[this.findChoice(name)];
            if (choice === undefined) {
                let problem = "'" + name + "' is not one of ";
                for (let i = 0; i < this.choices.length; i++) {
                    if (i > 0) {
                        problem += ", ";
                    }
                    problem += this.choices[i]?.getName() ?? "";
                }
                this.reportValueError(diagnostics, problem);
                return false;
            }
            if (parsed.includes(choice.getValue())) {
                this.reportValueError(diagnostics, "'" + name + "' is given twice");
                return false;
            }
            parsed.push(choice.getValue());
            begin = comma + 1;
        }
        this.values = parsed;
        return true;
    }

    public getValueListSize(): number {
        return this.values.length;
    }

    public getValueAt(index: number): number {
        return this.values[index] ?? 0;
    }

    public containsValue(choiceValue: number): boolean {
        return this.values.includes(choiceValue);
    }

    public override hasValue(): boolean {
        return this.values.length > 0;
    }

    public override appendDefaultValue(_out: StringBuilder): void {}

    public override appendCurrentValue(out: StringBuilder): void {
        for (let i = 0; i < this.values.length; i++) {
            if (i > 0) {
                out.append(",");
            }
            for (const choice of this.choices) {
                if (choice.getValue() === this.values[i]) {
                    out.append(choice.getName());
                    break;
                }
            }
        }
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, markdown: boolean): void {
        CommandLineChoiceTable.append(out, indent, markdown, this.choices);
    }
}
