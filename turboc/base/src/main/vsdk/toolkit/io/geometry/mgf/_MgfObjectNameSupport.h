#ifndef __MGF_OBJECT_NAME_SUPPORT__
#define __MGF_OBJECT_NAME_SUPPORT__

#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"

class _MgfObjectNameSupport {
  private:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleObject2Entity(const ArrayList<String> &av, _MgfReaderState *stateRef);

  public:
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void closeObjectsOpenAtEnd(_MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static int handleObjectEntity(const ArrayList<String> &argv, _MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void mgfObjectNewSurface(_MgfReaderState *stateRef);
    /// BORROW: `stateRef`: valid during the call; never deleted here.
    static void mgfObjectSurfaceDone(_MgfReaderState *stateRef);
};

#endif
