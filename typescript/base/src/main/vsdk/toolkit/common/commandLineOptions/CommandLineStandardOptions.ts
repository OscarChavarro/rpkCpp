import { CommandLineOptionGroup } from "./CommandLineOptionGroup.js";
import { FlagOption } from "./FlagOption.js";

/**
The options every `CommandLineParser` has: `--help` (`-h`), and
`--print-configuration` when the program enables it.
*/
export class CommandLineStandardOptions extends CommandLineOptionGroup {
    private readonly help: FlagOption;
    private readonly printConfiguration: FlagOption;
    private printConfigurationEnabled = false;

    public constructor() {
        super("help", "Help options");
        this.help = new FlagOption("help", "Print this help and exit.", false, false);
        this.printConfiguration = new FlagOption(
            "print-configuration",
            "Print the value of every option, as a command line that gives the same configuration, and exit.",
            false,
            false,
        );
        this.help.setShortName("h");
        this.addOption(this.help);
    }

    public enablePrintConfiguration(): void {
        if (!this.printConfigurationEnabled) {
            this.printConfigurationEnabled = true;
            this.addOption(this.printConfiguration);
        }
    }

    public isHelpRequested(): boolean {
        return this.help.getValue();
    }

    public isConfigurationRequested(): boolean {
        return this.printConfigurationEnabled && this.printConfiguration.getValue();
    }
}
