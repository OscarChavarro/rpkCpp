package vsdk.toolkit.io.bin;

/**
The binary scene build file: the calls an MGF reader made on its scene
builder, in order, so that reading the file makes the same calls on another
builder. It holds nothing of the builder's own model and nothing that can be
computed again (normals of faces, areas, bounds).

Layout, little-endian:
- the 16 bytes of MAGIC, then the version (int32);
- one record per call: its code (one byte), then its arguments:
  - CALL_DEFINE_MATERIAL: name (string), sided (byte), the emission,
    reflection and transmission lobes (each: present (byte), and when
    present the diffuse and the non-diffuse colors (3 doubles each) and the
    exponent (double)), the real and imaginary refraction index (doubles);
  - CALL_SELECT_MATERIAL: material handle (int32, -1 for the initial
    material);
  - CALL_END_SURFACE: object name (string, empty when there is none);
  - CALL_ADD_VERTEX: point (3 doubles), has normal (byte), normal (3
    doubles, only when it has one);
  - CALL_ADD_BACK_VERTEX: vertex index (int32);
  - CALL_ADD_FACE: number of vertices (byte, 3 or 4), their indices (int32
    each), reversed (byte), with back face (byte);
  - the other calls have no arguments;
- the file ends after CALL_END_SCENE.

A string is its length in bytes (int32) followed by its bytes. A vertex
index counts the CALL_ADD_VERTEX records from 0; a material handle counts the
CALL_DEFINE_MATERIAL records from 0. Every double is the IEEE 754 binary64
value the reader gave the builder.
*/
public final class MgfSceneBuildFormat {
    public static final byte[] MAGIC = {
        'R', 'P', 'K', '_', 'M', 'G', 'F', '_',
        'B', 'U', 'I', 'L', 'D', 0, 0, 0
    };
    public static final int VERSION = 1;

    // Header of the files written before the build file, which held a copy
    // of RenderPark's model: recognized to refuse them with a message
    public static final byte[] MODEL_SNAPSHOT_MAGIC = {
        'R', 'P', 'K', '_', 'M', 'G', 'F', '_',
        'B', 'I', 'N', '_', '1', 0, 0, 0
    };

    public static final int CALL_BEGIN_SCENE = 1;
    public static final int CALL_END_SCENE = 2;
    public static final int CALL_DEFINE_MATERIAL = 3;
    public static final int CALL_SELECT_MATERIAL = 4;
    public static final int CALL_BEGIN_SURFACE = 5;
    public static final int CALL_END_SURFACE = 6;
    public static final int CALL_BEGIN_OBJECT = 7;
    public static final int CALL_END_OBJECT = 8;
    public static final int CALL_ADD_VERTEX = 9;
    public static final int CALL_ADD_BACK_VERTEX = 10;
    public static final int CALL_ADD_FACE = 11;

    // Longest string accepted when reading
    public static final int MAXIMUM_STRING_BYTES = 65536;

    private MgfSceneBuildFormat() {
    }
}
