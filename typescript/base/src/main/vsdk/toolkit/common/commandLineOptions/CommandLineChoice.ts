/**
One value of a choice option: the text written on the command line (lower
case words joined by `-`), the integer the program turns into its
enumeration, and the description shown by the help. A program keeps its
tables as private static constants of the class that declares the option.
*/
export class CommandLineChoice {
    private readonly name: string;
    private readonly value: number;
    private readonly description: string;

    public constructor(name: string, value: number, description: string) {
        this.name = name;
        this.value = value;
        this.description = description;
    }

    public getName(): string {
        return this.name;
    }

    public getValue(): number {
        return this.value;
    }

    public getDescription(): string {
        return this.description;
    }
}
