#ifndef __READER_WRL__
#define __READER_WRL__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"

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
class ReaderWrl {
  public:
    /**
    @param diagnosticsRef where problems are added; may be nullptr
    @return the document, to be deleted by the caller, or nullptr when an
    error stopped the reading
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read; never deleted here.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    /// OWN (return): new document, or null when an error stops the read; the caller deletes it.
    static WrlDocument *readDocument(PersistenceElement *sourceRef, ArrayList<WrlDiagnostic> *diagnosticsRef);

    /// True when one of the diagnostics is an error
    static BOOLEAN hasErrors(const ArrayList<WrlDiagnostic> &diagnostics);
};

#endif
