#ifndef __WRL_NODE_FIELD__
#define __WRL_NODE_FIELD__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.h"

/**
A field written in a node body: `radius 2`, or inside a PROTO body
`radius IS size` (then it has no value, but the name of the interface
field it is mapped to). It may also map an event (`set_x IS y`).
*/
class WrlNodeField {
  private:
    java::String name;
    WrlFieldValue value;
    java::String isTarget;

  public:
    // Only used by ArrayList
    WrlNodeField();
    WrlNodeField(const java::String &inName, const WrlFieldValue &inValue);
    WrlNodeField(const java::String &inName, const java::String &inIsTarget);

    const java::String &getName() const;
    const WrlFieldValue &getValue() const;
    bool isMapped() const;
    const java::String &getIsTarget() const;
};

#endif
