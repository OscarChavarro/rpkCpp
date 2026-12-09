#ifndef __MGF_FILE_INCLUDE_RESOLVER__
#define __MGF_FILE_INCLUDE_RESOLVER__

#include "vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver.h"

/**
Included MGF files from the local file system. A gzip file, known by its
magic number and not by its name, is read inflated.
*/
class MgfFileIncludeResolver final : public MgfIncludeResolver {
  public:
    PersistenceElement *open(const java::String &name) override;
};

#endif
