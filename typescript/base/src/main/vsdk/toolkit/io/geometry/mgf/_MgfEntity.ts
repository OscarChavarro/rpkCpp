/**
The MGF entities (doc/references/mgfFileFormatSpecs/entcont.html): their
numbers and their names
*/
export class _MgfEntity {
    public static readonly COMMENT = 0; // #
    public static readonly COLOR = 1; // c
    public static readonly CCT = 2; // cct
    public static readonly CONE = 3; // cone
    public static readonly C_MIX = 4; // cmix
    public static readonly C_SPEC = 5; // cspec
    public static readonly CXY = 6; // cxy
    public static readonly CYLINDER = 7; // cyl
    public static readonly ED = 8; // ed
    public static readonly FACE = 9; // f
    public static readonly INCLUDE = 10; // i
    public static readonly IES = 11; // ies
    public static readonly IR = 12; // ir
    public static readonly MGF_MATERIAL = 13; // m
    public static readonly MGF_NORMAL = 14; // n
    public static readonly OBJECT = 15; // o
    public static readonly MGF_POINT = 16; // p
    public static readonly PRISM = 17; // prism
    public static readonly RD = 18; // rd
    public static readonly RING = 19; // ring
    public static readonly RS = 20; // rs
    public static readonly SIDES = 21; // sides
    public static readonly SPHERE = 22; // sph
    public static readonly TD = 23; // td
    public static readonly TORUS = 24; // torus
    public static readonly TS = 25; // ts
    public static readonly VERTEX = 26; // v
    public static readonly TRANSFORM = 27; // xf
    public static readonly TOTAL_NUMBER_OF_ENTITIES = 28;

    // prettier-ignore
    private static readonly NAMES: readonly string[] = [
        "#", "c", "cct", "cone", "cmix", "cspec", "cxy", "cyl", "ed", "f", "i", "ies", "ir", "m",
        "n", "o", "p", "prism", "rd", "ring", "rs", "sides", "sph", "td", "torus", "ts", "v", "xf",
    ];

    private constructor() {}

    public static name(number: number): string {
        return _MgfEntity.NAMES[number]!;
    }

    /** The number of an entity name, or -1 when it is not an MGF entity */
    public static number(name: string): number {
        for (let i = 0; i < _MgfEntity.TOTAL_NUMBER_OF_ENTITIES; i++) {
            if (name === _MgfEntity.NAMES[i]) {
                return i;
            }
        }
        return -1;
    }
}
