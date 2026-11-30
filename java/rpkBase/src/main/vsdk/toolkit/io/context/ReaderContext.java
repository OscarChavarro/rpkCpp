package vsdk.toolkit.io.context;

import java.io.InputStream;

/**
State of one MGF input file while it is read; an included file pushes its own
context, whose prev is the enclosing one.
*/
public class ReaderContext {
    public static final int MGF_MAXIMUM_INPUT_LINE_LENGTH = 4096;
    public static final int MGF_MAXIMUM_ARGUMENT_COUNT = (MGF_MAXIMUM_INPUT_LINE_LENGTH / 4);
    // Width of the file name field of the binary model format
    public static final int BINARY_FILE_NAME_FIELD_LENGTH = 96;

    public String fileName;
    public InputStream inputStream; // stream pointer
    public int fileContextId;
    public String inputLine; // Current line, with its end of line character
    public int lineNumber;
    public char isPipe; // Flag indicating whether input comes from a pipe or a real file
    public ReaderContext prev; // Previous context

    public ReaderContext() {
        fileName = "";
        inputStream = null;
        fileContextId = 0;
        inputLine = "";
        lineNumber = 0;
        isPipe = 0;
        prev = null;
    }
}
