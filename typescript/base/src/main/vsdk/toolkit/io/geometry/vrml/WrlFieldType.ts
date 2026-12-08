import { WrlFieldTypeId } from "./WrlFieldTypeId.js";

/**
Names and shapes of the VRML 97 field types. A multiple-valued type (`MF`)
holds any number of values of its single-valued type (`SF`); each single
value is a fixed number of numbers (`getComponents`), a string, a node, or
for `SFImage` a variable list of integers.
*/
export class WrlFieldType {
    private static readonly NAMES: string[] = [
        "SFBool",
        "SFColor",
        "SFFloat",
        "SFImage",
        "SFInt32",
        "SFNode",
        "SFRotation",
        "SFString",
        "SFTime",
        "SFVec2f",
        "SFVec3f",
        "MFColor",
        "MFFloat",
        "MFInt32",
        "MFNode",
        "MFRotation",
        "MFString",
        "MFTime",
        "MFVec2f",
        "MFVec3f",
        "unknown",
    ];

    private static readonly COMPONENTS: Int32Array = new Int32Array([
        1, 3, 1, 0, 1, 0, 4, 0, 1, 2, 3, 3, 1, 1, 0, 4, 0, 1, 2, 3, 0,
    ]);

    private static readonly SINGLE_TYPES: WrlFieldTypeId[] = [
        WrlFieldTypeId.WRL_SFBOOL,
        WrlFieldTypeId.WRL_SFCOLOR,
        WrlFieldTypeId.WRL_SFFLOAT,
        WrlFieldTypeId.WRL_SFIMAGE,
        WrlFieldTypeId.WRL_SFINT32,
        WrlFieldTypeId.WRL_SFNODE,
        WrlFieldTypeId.WRL_SFROTATION,
        WrlFieldTypeId.WRL_SFSTRING,
        WrlFieldTypeId.WRL_SFTIME,
        WrlFieldTypeId.WRL_SFVEC2F,
        WrlFieldTypeId.WRL_SFVEC3F,
        WrlFieldTypeId.WRL_SFCOLOR,
        WrlFieldTypeId.WRL_SFFLOAT,
        WrlFieldTypeId.WRL_SFINT32,
        WrlFieldTypeId.WRL_SFNODE,
        WrlFieldTypeId.WRL_SFROTATION,
        WrlFieldTypeId.WRL_SFSTRING,
        WrlFieldTypeId.WRL_SFTIME,
        WrlFieldTypeId.WRL_SFVEC2F,
        WrlFieldTypeId.WRL_SFVEC3F,
        WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE,
    ];

    /**
    The name as the specification writes it ("SFVec3f"), or "unknown"
    */
    public static getName(type: WrlFieldTypeId): string {
        return WrlFieldType.NAMES[type]!;
    }

    /**
    The type of a name, or `WRL_UNKNOWN_FIELD_TYPE`
    */
    public static fromName(name: string): WrlFieldTypeId {
        for (let i: number = 0; i < WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE; i++) {
            if (name === WrlFieldType.NAMES[i]) {
                return i as WrlFieldTypeId;
            }
        }
        return WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
    }

    public static isMultiple(type: WrlFieldTypeId): boolean {
        return type >= WrlFieldTypeId.WRL_MFCOLOR && type <= WrlFieldTypeId.WRL_MFVEC3F;
    }

    /**
    The single-valued type of a multiple-valued one; itself otherwise
    */
    public static getSingleType(type: WrlFieldTypeId): WrlFieldTypeId {
        return WrlFieldType.SINGLE_TYPES[type]!;
    }

    /**
    Numbers that make one single value: 1 for SFBool (stored as 0 or 1),
    SFFloat, SFTime and SFInt32; 2 for SFVec2f; 3 for SFColor and SFVec3f;
    4 for SFRotation; 0 for SFString, SFNode and SFImage (variable).
    */
    public static getComponents(type: WrlFieldTypeId): number {
        return WrlFieldType.COMPONENTS[type]!;
    }
}
