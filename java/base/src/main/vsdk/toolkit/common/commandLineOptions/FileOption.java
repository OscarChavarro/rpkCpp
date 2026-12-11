package vsdk.toolkit.common.commandLineOptions;

/**
A text option that names a file: it only changes the value name of the
help to `FILE`
*/
public class FileOption extends StringOption
{
    public FileOption(String name, String description, String defaultValue)
    {
        super(name, "FILE", description, defaultValue);
    }
}
