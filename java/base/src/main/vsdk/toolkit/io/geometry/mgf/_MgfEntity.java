package vsdk.toolkit.io.geometry.mgf;

/**
The MGF entities (doc/references/mgfFileFormatSpecs/entcont.html): their
numbers and their names
*/
public final class _MgfEntity {
    public static final int COMMENT = 0; // #
    public static final int COLOR = 1; // c
    public static final int CCT = 2; // cct
    public static final int CONE = 3; // cone
    public static final int C_MIX = 4; // cmix
    public static final int C_SPEC = 5; // cspec
    public static final int CXY = 6; // cxy
    public static final int CYLINDER = 7; // cyl
    public static final int ED = 8; // ed
    public static final int FACE = 9; // f
    public static final int INCLUDE = 10; // i
    public static final int IES = 11; // ies
    public static final int IR = 12; // ir
    public static final int MGF_MATERIAL = 13; // m
    public static final int MGF_NORMAL = 14; // n
    public static final int OBJECT = 15; // o
    public static final int MGF_POINT = 16; // p
    public static final int PRISM = 17; // prism
    public static final int RD = 18; // rd
    public static final int RING = 19; // ring
    public static final int RS = 20; // rs
    public static final int SIDES = 21; // sides
    public static final int SPHERE = 22; // sph
    public static final int TD = 23; // td
    public static final int TORUS = 24; // torus
    public static final int TS = 25; // ts
    public static final int VERTEX = 26; // v
    public static final int TRANSFORM = 27; // xf
    public static final int TOTAL_NUMBER_OF_ENTITIES = 28;

    private static final String[] NAMES = {
        "#", "c", "cct", "cone", "cmix", "cspec", "cxy", "cyl", "ed", "f", "i", "ies", "ir", "m",
        "n", "o", "p", "prism", "rd", "ring", "rs", "sides", "sph", "td", "torus", "ts", "v", "xf"
    };

    public static String name(int number)
    {
        return NAMES[number];
    }

    /** The number of an entity name, or -1 when it is not an MGF entity */
    public static int number(String name)
    {
        for ( int i = 0; i < TOTAL_NUMBER_OF_ENTITIES; i++ ) {
            if ( name.equals(NAMES[i]) ) {
                return i;
            }
        }
        return -1;
    }
}
