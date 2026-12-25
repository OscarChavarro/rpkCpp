#ifndef __WRL_FIELD_TYPE__
#define __WRL_FIELD_TYPE__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"

/**
The 20 field types of VRML 97 (ISO/IEC 14772-1:1997, clause 5), and
`WRL_UNKNOWN_FIELD_TYPE` for a name that is none of them.
*/
enum WrlFieldTypeId {
    WRL_SFBOOL,
    WRL_SFCOLOR,
    WRL_SFFLOAT,
    WRL_SFIMAGE,
    WRL_SFINT32,
    WRL_SFNODE,
    WRL_SFROTATION,
    WRL_SFSTRING,
    WRL_SFTIME,
    WRL_SFVEC2F,
    WRL_SFVEC3F,
    WRL_MFCOLOR,
    WRL_MFFLOAT,
    WRL_MFINT32,
    WRL_MFNODE,
    WRL_MFROTATION,
    WRL_MFSTRING,
    WRL_MFTIME,
    WRL_MFVEC2F,
    WRL_MFVEC3F,
    WRL_UNKNOWN_FIELD_TYPE
};

/**
Names and shapes of the VRML 97 field types. A multiple-valued type (`MF`)
holds any number of values of its single-valued type (`SF`); each single
value is a fixed number of numbers (`getComponents`), a string, a node, or
for `SFImage` a variable list of integers.
*/
class WrlFieldType {
  private:
    /// BORROW: string constant; never deleted.
    static const char *const NAMES[];
    static const int COMPONENTS[];
    static const WrlFieldTypeId SINGLE_TYPES[];

  public:
    /// The name as the specification writes it ("SFVec3f"), or "unknown"
    /// BORROW (return): string constant; never deleted.
    static const char *getName(WrlFieldTypeId type);

    /// The type of a name, or `WRL_UNKNOWN_FIELD_TYPE`
    static WrlFieldTypeId fromName(const String &name);

    static BOOLEAN isMultiple(WrlFieldTypeId type);

    /// The single-valued type of a multiple-valued one; itself otherwise
    static WrlFieldTypeId getSingleType(WrlFieldTypeId type);

    /**
    Numbers that make one single value: 1 for SFBool (stored as 0 or 1),
    SFFloat, SFTime and SFInt32; 2 for SFVec2f; 3 for SFColor and SFVec3f;
    4 for SFRotation; 0 for SFString, SFNode and SFImage (variable).
    */
    static int getComponents(WrlFieldTypeId type);
};

#endif
