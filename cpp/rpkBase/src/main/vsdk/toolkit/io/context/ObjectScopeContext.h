#ifndef __OBJECT_SCOPE_CONTEXT__
#define __OBJECT_SCOPE_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/context/ParseErrorContext.h"

class ObjectScopeContext {
  private:
    java::ArrayList<java::String> objectNamesList; // Innermost object last

    // Not copyable: declared, not defined
    ObjectScopeContext(const ObjectScopeContext &);
    ObjectScopeContext &operator=(const ObjectScopeContext &);

  public:
    ObjectScopeContext();
    ~ObjectScopeContext();

    int pushName(const java::String &name);
    int popName();
    void clear();

    int getNumberOfOpenObjects() const;
    // Name of the innermost open object; there must be one
    const java::String &getInnermostName() const;
};

#endif
