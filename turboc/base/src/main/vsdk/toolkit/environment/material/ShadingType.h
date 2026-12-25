#ifndef __SHADING_TYPE__
#define __SHADING_TYPE__

enum ShadingType {
    SHADING_NOLIGHT = 0,
    SHADING_FLAT = 1,
    SHADING_GOURAUD = 2,
    SHADING_PHONG = 3,
    SHADING_COOK_TERRANCE = 4
};

class ShadingTypeUtil {
public:
    static ShadingType fromCode(int code);
    static ShadingType next(ShadingType value);
    /**
    @return the name of the Java enum constant (i.e. "PHONG"), as Java's
    `ShadingType.name()`
    */
    /// BORROW (return): string constant; never deleted by the caller.
    static const char* name(ShadingType value);
};

#endif
