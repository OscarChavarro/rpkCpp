#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlParser.h"

WrlDocument *
ReaderWrl::readDocument(PersistenceElement *source, java::ArrayList<WrlDiagnostic> *diagnostics)
{
    _WrlParser parser(source, diagnostics);
    return parser.parseDocument();
}

bool
ReaderWrl::hasErrors(const java::ArrayList<WrlDiagnostic> &diagnostics)
{
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        if ( diagnostics.get(i).isError() ) {
            return true;
        }
    }
    return false;
}
