package vsdk.toolkit.io.geometry.vrml;

/**
The 20 field types of VRML 97 (ISO/IEC 14772-1:1997, clause 5), and
`WRL_UNKNOWN_FIELD_TYPE` for a name that is none of them.
*/
public enum WrlFieldTypeId {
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
}
