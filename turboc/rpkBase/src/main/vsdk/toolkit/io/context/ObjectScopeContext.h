#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __OBJECT_SCOPE_CONTEXT__
#define __OBJECT_SCOPE_CONTEXT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/context/ParseErrorContext.h"

class ObjectScopeContext {
  private:
    ArrayList<String> objectNamesList; // Innermost object last

  public:
    ObjectScopeContext();
    ~ObjectScopeContext();

    int pushName(const String &name);
    int popName();
    void clear();

    int getNumberOfOpenObjects() const;
    // Name of the innermost open object; there must be one
    const String &getInnermostName() const;

    ObjectScopeContext(const ObjectScopeContext &);
    ObjectScopeContext &operator=(const ObjectScopeContext &);
};

#endif
