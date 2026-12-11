import { StringOption } from "./StringOption.js";

/**
A text option whose value is a file name: the help calls the value `FILE`
*/
export class FileOption extends StringOption {
    public constructor(name: string, description: string, defaultValue: string | null) {
        super(name, "FILE", description, defaultValue);
    }
}
