#ifndef __MGF_FILE_INCLUDE_RESOLVER__
#define __MGF_FILE_INCLUDE_RESOLVER__

#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"

/**
Included MGF files from the local file system. A gzip file, known by its
magic number and not by its name, is read inflated.
*/
class MgfFileIncludeResolver : public MgfIncludeResolver {
  public:
    /// OWN (return): new element, or null when it can not be had; the caller deletes it.
    PersistenceElement *open(const String &name);
};

#endif
