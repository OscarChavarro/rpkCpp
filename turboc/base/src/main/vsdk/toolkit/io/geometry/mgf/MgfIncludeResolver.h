#ifndef __MGF_INCLUDE_RESOLVER__
#define __MGF_INCLUDE_RESOLVER__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

/**
Where the MGF reader gets the files that an "i" entity names. The reader
itself never opens anything: an application gives a resolver over files,
memory or a network. Names are resolved by the reader, with `resolve`,
before `open`.
*/
class MgfIncludeResolver {
  public:
    virtual ~MgfIncludeResolver();

    /**
    @param name a resolved name
    @return the data, to be deleted by the caller, or NULL when it can
    not be had
    */
    /// OWN (return): new element, or null when it can not be had; the caller deletes it.
    virtual PersistenceElement *open(const String &name) = 0;

    /**
    The name relative to the folder of the file that includes it (MGF
    paths use '/'); a name included from a file without folder is kept
    */
    static String resolve(const String &name, const String &includingName);
};

#endif
