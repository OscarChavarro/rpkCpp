#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

WrlDocument *
ReaderWrl::readDocument(PersistenceElement *sourceRef, ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    _WrlParser parser(sourceRef, diagnosticsRef);
    return parser.parseDocument();
}

BOOLEAN
ReaderWrl::hasErrors(const ArrayList<WrlDiagnostic> &diagnostics)
{
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        if ( diagnostics.get(i).isError() ) {
            return TRUE;
        }
    }
    return FALSE;
}
