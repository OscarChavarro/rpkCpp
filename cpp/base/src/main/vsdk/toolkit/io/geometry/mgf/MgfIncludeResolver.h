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
    @return the data, to be deleted by the caller, or nullptr when it can
    not be had
    */
    virtual PersistenceElement *open(const java::String &name) = 0;

    /**
    The name relative to the folder of the file that includes it (MGF
    paths use '/'); a name included from a file without folder is kept
    */
    static java::String resolve(const java::String &name, const java::String &includingName);
};

#endif
