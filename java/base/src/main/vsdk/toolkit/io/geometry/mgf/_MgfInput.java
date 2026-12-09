package vsdk.toolkit.io.geometry.mgf;

import java.io.IOException;
import java.util.ArrayList;
import vsdk.toolkit.io.PersistenceElement;

/**
State of one MGF input while it is read; an included file pushes its own,
whose previous is the enclosing one.
While an "xf -a" array is open, the physical lines read after its start are
kept, so that the array body is read again from memory: any input works,
including one that can not seek.
*/
public class _MgfInput {
    private final String fileName;
    private final PersistenceElement source;
    private final boolean ownsSource;
    private final int id;
    private String inputLine;
    private int lineNumber;
    private final ArrayList<String> keptLines;
    private int firstKeptLineNumber; // Line number before the first kept line was read
    private int nextKeptLine; // Kept line read next; the size of keptLines when reading the input
    private int openArrays;
    private final _MgfInput previous;

    /**
    @param inSource the input, positioned at its start; closed with this
    context when inOwnsSource
    */
    public _MgfInput(String inFileName, PersistenceElement inSource, boolean inOwnsSource, int inId, _MgfInput inPrevious)
    {
        fileName = inFileName;
        source = inSource;
        ownsSource = inOwnsSource;
        id = inId;
        inputLine = "";
        lineNumber = 0;
        keptLines = new ArrayList<String>();
        firstKeptLineNumber = 0;
        nextKeptLine = 0;
        openArrays = 0;
        previous = inPrevious;
    }

    // Closes the source when it is owned
    public void close()
    {
        if ( ownsSource && source != null ) {
            try {
                source.close();
            }
            catch ( IOException e ) {
                // Nothing more is read from it
            }
        }
    }

    public String getFileName()
    {
        return fileName;
    }

    // Distinguishes the inputs read, also those read one after the other
    public int getId()
    {
        return id;
    }

    // Physical lines read so far
    public int getLineNumber()
    {
        return lineNumber;
    }

    // The current line: its physical lines, joined by '\n' when continued
    // with '\\', without the last end of line
    public String getInputLine()
    {
        return inputLine;
    }

    public _MgfInput getPrevious()
    {
        return previous;
    }

    // The next physical line, or null at the end of the input
    private String readPhysicalLine()
    {
        String line;
        if ( nextKeptLine < keptLines.size() ) {
            line = keptLines.get(nextKeptLine++);
        }
        else {
            if ( source == null ) {
                return null;
            }
            try {
                line = source.readAsciiLine();
            }
            catch ( IOException e ) {
                return null;
            }
            if ( openArrays > 0 ) {
                keptLines.add(line);
                nextKeptLine = keptLines.size();
            }
        }
        lineNumber++;
        return line;
    }

    /**
    Reads the next line, of any length. A physical line that ends with '\\'
    continues on the next one. The end of a line is LF or CRLF: the source drops
    the CR, so a '\\' before CRLF continues the line too.
    @return false at the end of the input
    */
    public boolean readNextLine()
    {
        String physicalLine = readPhysicalLine();
        if ( physicalLine == null ) {
            inputLine = "";
            return false;
        }
        String line = physicalLine;
        while ( physicalLine.length() > 0 && physicalLine.charAt(physicalLine.length() - 1) == '\\' ) {
            physicalLine = readPhysicalLine();
            if ( physicalLine == null ) {
                break;
            }
            line = line + "\n" + physicalLine;
        }
        inputLine = line;
        return true;
    }

    // An array starts after the current line: its lines are kept from here
    public void beginArray()
    {
        if ( openArrays == 0 && nextKeptLine == keptLines.size() ) {
            keptLines.clear();
            nextKeptLine = 0;
            firstKeptLineNumber = lineNumber;
        }
        openArrays++;
    }

    // Reads again from the line after the given one; MGF_OK or MGF_ERROR_FILE_SEEK_ERROR
    public int rewindTo(int inLineNumber)
    {
        int index = inLineNumber - firstKeptLineNumber;
        if ( openArrays <= 0 || index < 0 || index > keptLines.size() ) {
            return MgfError.MGF_ERROR_FILE_SEEK_ERROR;
        }
        nextKeptLine = index;
        lineNumber = inLineNumber;
        return MgfError.MGF_OK;
    }

    // An array started by beginArray has ended
    public void endArray()
    {
        if ( openArrays > 0 ) {
            openArrays--;
        }
        if ( openArrays == 0 && nextKeptLine == keptLines.size() ) {
            keptLines.clear();
            nextKeptLine = 0;
        }
    }
}
