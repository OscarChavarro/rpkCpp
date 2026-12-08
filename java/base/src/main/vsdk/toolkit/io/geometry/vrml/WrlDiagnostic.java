package vsdk.toolkit.io.geometry.vrml;


/* ENUM WrlDiagnosticSeverity: move to WrlDiagnosticSeverity.java */

enum WrlDiagnosticSeverity {
    WRL_WARNING,
    WRL_ERROR
}

/**
A problem found while reading a VRML file: its severity, the line where it
was found (1 is the header) and a message. Readers report problems with
these instead of throwing.
*/
public class WrlDiagnostic {
    private WrlDiagnosticSeverity severity;

    private int line;

    private String message;

    public WrlDiagnostic()
    {
        this.severity = WrlDiagnosticSeverity.WRL_ERROR;
        this.line = 0;
        this.message = new String();
        
    }

    public WrlDiagnostic(WrlDiagnosticSeverity inSeverity, int inLine, String inMessage)
    {
        this.severity = inSeverity;
        this.line = inLine;
        this.message = inMessage;
        
    }

    public WrlDiagnosticSeverity getSeverity()
    {
        return severity;
    }

    public boolean isError()
    {
        return severity == WrlDiagnosticSeverity.WRL_ERROR;
    }

    public int getLine()
    {
        return line;
    }

    public String getMessage()
    {
        return message;
    }

    /**
    "line 12: error: message"
    */
    public String toString()
    {
        return String.valueOf("line ") + String.valueOf(line) +
            (severity == WrlDiagnosticSeverity.WRL_ERROR ? ": error: " : ": warning: ") + message;
    }
}
