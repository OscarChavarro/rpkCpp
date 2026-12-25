#ifndef __MGF_READER__
#define __MGF_READER__

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
Reader of MGF scenes (doc/references/mgfFileFormatSpecs/). It reads lines
from a `PersistenceElement`, splits each line into words and gives each
entity to its handler (_MgfEntityControl::mgfHandle). An "i" entity reads the
included file through the same loop, inside a transform when it has one.
The scene goes to a `MgfSceneBuilder`, in input order.
*/
class MgfReader {
  private:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int parseCurrentLine(_MgfReaderState *stateRef);

  public:
    /**
    Reads one MGF stream; included files come from the resolver.
    @param sourceRef the scene, positioned at its start (not owned)
    @param sourceName the name of the scene, for diagnostics and to resolve
    the names of included files
    @param includesRef opens the files of "i" entities; NULL when there is
    none (an "i" entity is then an error)
    @return MGF_OK or the first error, already reported
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read; never deleted here.
    /// BORROW: `includesRef`: resolver of the caller, or null; valid during the read; never deleted
    /// here.
    /// BORROW: `builderRef`: scene builder of the caller; valid during the read; never deleted
    /// here.
    static int read(
        PersistenceElement *sourceRef,
        const String &sourceName,
        MgfIncludeResolver *includesRef,
        const MgfReaderConfiguration &configuration,
        MgfSceneBuilder *builderRef);

    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleIncludedFile(const ArrayList<String> &av, _MgfReaderState *stateRef);
};

#endif
