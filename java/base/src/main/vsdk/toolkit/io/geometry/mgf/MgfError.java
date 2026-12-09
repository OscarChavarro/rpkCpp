package vsdk.toolkit.io.geometry.mgf;

/**
The results of reading MGF: OK or an error code, with its message
*/
public final class MgfError {
    public static final int MGF_OK = 0; // normal return value
    public static final int MGF_ERROR_UNKNOWN_ENTITY = 1;
    public static final int MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS = 2;
    public static final int MGF_ERROR_ARGUMENT_TYPE = 3;
    public static final int MGF_ERROR_ILLEGAL_ARGUMENT_VALUE = 4;
    public static final int MGF_ERROR_UNDEFINED_REFERENCE = 5;
    public static final int MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE = 6;
    public static final int MGF_ERROR_IN_INCLUDED_FILE = 7;
    public static final int MGF_ERROR_OUT_OF_MEMORY = 8;
    public static final int MGF_ERROR_FILE_SEEK_ERROR = 9;
    public static final int MGF_ERROR_UNMATCHED_CONTEXT_CLOSE = 12;
    public static final int MGF_NUMBER_OF_ERRORS = 13;

    // Numbered as Ward's parser; this reader does not give codes 10 and 11
    private static final String[] MESSAGES = {
        "No error",
        "Unknown entity",
        "Wrong number of arguments",
        "Wrong argument type",
        "Illegal argument value",
        "Undefined reference",
        "Cannot open input file",
        "Error in included file",
        "Out of memory",
        "Seek failure",
        "Illegal material specification",
        "Input line too long",
        "Unmatched context close"
    };

    public static String message(int code)
    {
        return MESSAGES[code];
    }
}
