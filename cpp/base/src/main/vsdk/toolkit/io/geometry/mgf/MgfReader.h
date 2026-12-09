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
    static int parseCurrentLine(_MgfReaderState *state);

  public:
    /**
    Reads one MGF stream; included files come from the resolver.
    @param source the scene, positioned at its start (not owned)
    @param sourceName the name of the scene, for diagnostics and to resolve
    the names of included files
    @param includes opens the files of "i" entities; nullptr when there is
    none (an "i" entity is then an error)
    @return MGF_OK or the first error, already reported
    */
    static int read(
        PersistenceElement *source,
        const java::String &sourceName,
        MgfIncludeResolver *includes,
        const MgfReaderConfiguration &configuration,
        MgfSceneBuilder *builder);

    static int handleIncludedFile(const java::ArrayList<java::String> &av, _MgfReaderState *state);
};

#endif
