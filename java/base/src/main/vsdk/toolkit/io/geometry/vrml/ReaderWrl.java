package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import vsdk.toolkit.io.PersistenceElement;

/**
Reader of the text of a VRML 97 file (ISO/IEC 14772-1:1997, UTF-8
encoding) into a `WrlDocument`: the whole language, including PROTO,
EXTERNPROTO, IS, DEF/USE, ROUTE and Script interfaces. It reads only through
a `PersistenceElement`, and never opens other resources (Inline,
EXTERNPROTO and texture URLs are left to the importer).

Problems are reported as diagnostics with their line. Unknown nodes and
fields, undefined names and wrong IS or ROUTE types are errors after which
reading goes on (the item is left out); a malformed value or structure
stops it, and no document is given.
*/
public class ReaderWrl {
    /**
    @param diagnostics where problems are added; may be nullptr
    @return the document, to be deleted by the caller, or nullptr when an
    error stopped the reading
    */
    public static WrlDocument readDocument(PersistenceElement source, ArrayList<WrlDiagnostic> diagnostics)
    {
        _WrlParser parser = new _WrlParser(source, diagnostics);
        return parser.parseDocument();
    }

    /**
    True when one of the diagnostics is an error
    */
    public static boolean hasErrors(ArrayList<WrlDiagnostic> diagnostics)
    {
        for ( int i = 0; i < diagnostics.size(); i++ ) {
            if ( diagnostics.get(i).isError() ) {
                return true;
            }
        }
        return false;
    }
}
