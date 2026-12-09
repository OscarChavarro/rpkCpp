package vsdk.toolkit.io.geometry.mgf;

/**
Receiver of the warnings a scene builder finds in what the MGF reader gives
it; the reader reports them at the position of the input being read
*/
public interface MgfWarningReporter {
    void warning(String message);
}
