#ifndef __WRL_FIELD_DECLARATION__
#define __WRL_FIELD_DECLARATION__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFieldValue.h"

/// How a field or event of a node interface may be used (VRML 97, 4.7)
enum WrlFieldAccess {
    WRL_FIELD,
    WRL_EXPOSED_FIELD,
    WRL_EVENT_IN,
    WRL_EVENT_OUT
};

/**
One declaration of a node interface: `field SFFloat radius 1`, `eventIn
SFBool set_bind`... Built-in and PROTO declarations of fields carry their
default value; EXTERNPROTO declarations carry none. The interface
declarations of a Script inside a PROTO body may be `IS`-mapped instead
(`eventIn SFBool clicked IS click`).
*/
class WrlFieldDeclaration {
  private:
    /// BORROW: string constant; never deleted.
    static const char *const ACCESS_NAMES[];

    WrlFieldAccess access;
    WrlFieldTypeId type;
    String name;
    BOOLEAN withValue;
    WrlFieldValue value;
    String isTarget;

  public:
    // Only used by ArrayList
    WrlFieldDeclaration();
    WrlFieldDeclaration(
        WrlFieldAccess inAccess,
        WrlFieldTypeId inType,
        const String &inName,
        BOOLEAN inWithValue,
        const WrlFieldValue &inValue,
        const String &inIsTarget);

    WrlFieldAccess getAccess() const;
    WrlFieldTypeId getType() const;
    const String &getName() const;
    BOOLEAN hasValue() const;
    const WrlFieldValue &getValue() const;
    BOOLEAN isMapped() const;
    const String &getIsTarget() const;

    /// Fields and exposedFields hold a value
    BOOLEAN holdsValue() const;
    /// eventIns and exposedFields receive events
    BOOLEAN receivesEvents() const;
    /// eventOuts and exposedFields send events
    BOOLEAN sendsEvents() const;

    /// "field", "exposedField", "eventIn" or "eventOut"
    /// BORROW (return): string constant; never deleted.
    static const char *getAccessName(WrlFieldAccess access);
};

#endif
