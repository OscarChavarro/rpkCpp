#ifndef __WRL_NODE_FIELD__
#define __WRL_NODE_FIELD__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.h"

/**
A field written in a node body: `radius 2`, or inside a PROTO body
`radius IS size` (then it has no value, but the name of the interface
field it is mapped to). It may also map an event (`set_x IS y`).
*/
class WrlNodeField {
  private:
    String name;
    WrlFieldValue value;
    String isTarget;

  public:
    // Only used by ArrayList
    WrlNodeField();
    WrlNodeField(const String &inName, const WrlFieldValue &inValue);
    WrlNodeField(const String &inName, const String &inIsTarget);

    const String &getName() const;
    const WrlFieldValue &getValue() const;
    BOOLEAN isMapped() const;
    const String &getIsTarget() const;
};

#endif
