#ifndef __MGF_OBJECT_CONTEXTS__
#define __MGF_OBJECT_CONTEXTS__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"

class _MgfObjectContexts {
  private:
    ArrayList<String> objectNamesList; // Innermost object last

    // Not copyable: declared, not defined
    _MgfObjectContexts(const _MgfObjectContexts &);
    _MgfObjectContexts &operator=(const _MgfObjectContexts &);

  public:
    _MgfObjectContexts();
    ~_MgfObjectContexts();

    int pushName(const String &name);
    int popName();
    void clear();

    int getNumberOfOpenObjects() const;
    // Name of the innermost open object; there must be one
    const String &getInnermostName() const;
};

#endif
