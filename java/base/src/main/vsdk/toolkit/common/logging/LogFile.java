package vsdk.toolkit.common.logging;

import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

/**
A text that a program writes piece by piece while it runs (a trace, a debug
log), in a file or in any other output stream. A log never stops the
program: when a write fails the log closes itself and writes nothing more.
Logger writes its reports into one when it is given one with
Logger.setOutput; by default they go to System.err.
*/
public final class LogFile
{
    private OutputStream stream;

    public LogFile()
    {
        stream = null;
    }

    /**
    Creates (or truncates) the file, closing what the log had open before.
    @return false when the file can not be created
    */
    public boolean open(String fileName)
    {
        close();
        try {
            stream = new FileOutputStream(fileName);
        }
        catch ( IOException e ) {
            stream = null;
        }
        return stream != null;
    }

    /**
    Writes into the stream from now on, closing what the log had open before;
    the log closes the stream when it is closed.
    @return false for a null stream
    */
    public boolean open(OutputStream outputStream)
    {
        close();
        stream = outputStream;
        return stream != null;
    }

    public boolean isOpen()
    {
        return stream != null;
    }

    /**
    Appends the text, in UTF-8 (nothing when the log is not open).
    */
    public void write(String text)
    {
        if ( stream == null || text == null || text.length() == 0 ) {
            return;
        }
        try {
            stream.write(text.getBytes(StandardCharsets.UTF_8));
            stream.flush();
        }
        catch ( IOException e ) {
            close();
        }
    }

    public void close()
    {
        if ( stream == null ) {
            return;
        }
        OutputStream closing = stream;
        stream = null;
        try {
            closing.close();
        }
        catch ( IOException e ) {
            // The log is closed anyway: nothing more is written to it
        }
    }
}
