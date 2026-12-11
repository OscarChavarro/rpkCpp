import { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineChoice } from "./CommandLineChoice.js";
import { CommandLineChoiceTable } from "./CommandLineChoiceTable.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option whose value is one of a table of choices, matched exactly. The
value is the `value` of the chosen `CommandLineChoice`.
*/
export class ChoiceOption extends CommandLineOption {
    private readonly choices: readonly CommandLineChoice[];
    private readonly defaultValue: number;
    private value: number;

    /**
    @param choices table of choices, which must outlive the option (a static
    table)
    @param defaultValue the `value` of one of the choices
    */
    public constructor(
        name: string,
        valueName: string,
        description: string,
        choices: readonly CommandLineChoice[],
        defaultValue: number,
    ) {
        super(name, 1, valueName, description);
        this.choices = choices;
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    /**
    @return the index of the choice called `name`, or -1
    */
    public findChoice(name: string): number {
        for (let i = 0; i < this.choices.length; i++) {
            if (name === this.choices[i]?.getName()) {
                return i;
            }
        }
        return -1;
    }

    /**
    Appends the names of the choices separated by ", "
    */
    public appendChoiceNames(out: StringBuilder): void {
        for (let i = 0; i < this.choices.length; i++) {
            if (i > 0) {
                out.append(", ");
            }
            out.append(this.choices[i]?.getName() ?? "");
        }
    }

    protected override parseValues(values: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const text = values[0] ?? "";
        const index = this.findChoice(text);
        const choice = this.choices[index];
        if (choice === undefined) {
            const problem = new StringBuilder();
            problem.append("'" + text + "' is not one of ");
            this.appendChoiceNames(problem);
            this.reportValueError(diagnostics, problem.toString());
            return false;
        }
        this.value = choice.getValue();
        return true;
    }

    public getValue(): number {
        return this.value;
    }

    public getDefaultValue(): number {
        return this.defaultValue;
    }

    public getChoiceCount(): number {
        return this.choices.length;
    }

    public getChoice(index: number): CommandLineChoice | undefined {
        return this.choices[index];
    }

    /**
    @return the name of the choice with the given value, or null
    */
    public getChoiceName(choiceValue: number): string | null {
        for (const choice of this.choices) {
            if (choice.getValue() === choiceValue) {
                return choice.getName();
            }
        }
        return null;
    }

    public override appendDefaultValue(out: StringBuilder): void {
        const name = this.getChoiceName(this.defaultValue);
        if (name !== null) {
            out.append(name);
        }
    }

    public override appendCurrentValue(out: StringBuilder): void {
        const name = this.getChoiceName(this.value);
        if (name !== null) {
            out.append(name);
        }
    }

    /**
    One line per choice: its name, padded to the longest name, and its
    description
    */
    public override appendHelpDetails(out: StringBuilder, indent: string, markdown: boolean): void {
        CommandLineChoiceTable.append(out, indent, markdown, this.choices);
    }

    public override checkDeclaration(): string {
        if (this.getChoiceName(this.defaultValue) === null) {
            return "default value is not one of the choices";
        }
        for (let i = 0; i < this.choices.length; i++) {
            for (let j = i + 1; j < this.choices.length; j++) {
                if (this.choices[i]?.getName() === this.choices[j]?.getName()) {
                    return "choice '" + (this.choices[i]?.getName() ?? "") + "' declared twice";
                }
            }
        }
        return "";
    }
}
