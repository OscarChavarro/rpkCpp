package vsdk.toolkit.io.bin;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.mgfBuilder.MgfMaterialDefinition;
import vsdk.toolkit.io.mgfBuilder.MgfSceneBuilder;

/**
Reads a scene build file (MgfSceneBuildFormat) and makes its calls, in
order, on a scene builder: the builder builds the same scene as from the MGF
file the build file was written from. The calls are checked before they are
made (known codes, vertex and material handles already created, 3 or 4
vertices per face), so a damaged file stops the reading with a message
instead of reaching the builder.
*/
public final class MgfSceneBuildReader {
    private final InputStream input;
    private final String fileName;
    private final MgfSceneBuilder builder;
    private int numberOfMaterials;
    private int numberOfVertices;
    private int numberOfCalls;

    // Read buffers, one per size
    private final byte[] oneByte;
    private final byte[] fourBytes;
    private final byte[] eightBytes;

    private MgfSceneBuildReader(InputStream inInput, String inFileName, MgfSceneBuilder inBuilder) {
        input = inInput;
        fileName = inFileName;
        builder = inBuilder;
        numberOfMaterials = 0;
        numberOfVertices = 0;
        numberOfCalls = 0;
        oneByte = new byte[1];
        fourBytes = new byte[4];
        eightBytes = new byte[8];
    }

    // True when the buffer was filled from the stream
    private static boolean readBytesChecked(InputStream input, byte[] buffer) {
        try {
            FilePersistenceElement.readBytes(input, buffer);
        }
        catch ( Exception e ) {
            return false;
        }
        return true;
    }

    private static boolean readHeader(InputStream input, String fileName, boolean reportProblems) {
        byte[] magic = new byte[16];
        if ( !readBytesChecked(input, magic) ) {
            if ( reportProblems ) {
                Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("'%s' is too short for a scene build file", fileName));
            }
            return false;
        }
        if ( !Arrays.equals(magic, MgfSceneBuildFormat.MAGIC) ) {
            if ( reportProblems ) {
                if ( Arrays.equals(magic, MgfSceneBuildFormat.MODEL_SNAPSHOT_MAGIC) ) {
                    Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("'%s' is a binary model of the former format (RPK_MGF_BIN_1), which is not read any more: write it again with -obf from its MGF file", fileName));
                }
                else {
                    Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("'%s' is not a scene build file", fileName));
                }
            }
            return false;
        }
        int version = 0;
        byte[] versionBytes = new byte[4];
        final boolean versionRead = readBytesChecked(input, versionBytes);
        if ( versionRead ) {
            version = (int)FilePersistenceElement.byteArray2longLE(versionBytes, 0);
        }
        if ( !versionRead || version != MgfSceneBuildFormat.VERSION ) {
            if ( reportProblems ) {
                Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("'%s': unsupported scene build file version %d (this program reads version %d)", fileName, version, MgfSceneBuildFormat.VERSION));
            }
            return false;
        }
        return true;
    }

    /**
    True when the file starts with the header of a build file
    */
    public static boolean isBuildFile(String fileName) {
        if ( fileName == null || fileName.isEmpty() ) {
            return false;
        }
        File file = new File(fileName);
        if ( !(file.exists() && file.canRead() && file.isFile()) ) {
            return false;
        }
        try ( FileInputStream fileInput = new FileInputStream(fileName) ) {
            return readHeader(fileInput, fileName, false);
        }
        catch ( Exception e ) {
            return false;
        }
    }

    /**
    False, with a message, when the file can not be read or is not a valid
    build file; the builder may then hold part of the scene
    */
    public static boolean read(String fileName, MgfSceneBuilder builder) {
        if ( fileName == null || fileName.isEmpty() || builder == null ) {
            return false;
        }
        File file = new File(fileName);
        if ( !(file.exists() && file.canRead() && file.isFile()) ) {
            Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("Can not read '%s'", fileName));
            return false;
        }
        try ( FileInputStream fileInput = new FileInputStream(fileName);
              BufferedInputStream input = new BufferedInputStream(fileInput) ) {
            if ( !readHeader(input, fileName, true) ) {
                return false;
            }
            MgfSceneBuildReader reader = new MgfSceneBuildReader(input, fileName, builder);
            return reader.readCalls();
        }
        catch ( java.io.IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("Can not read '%s'", fileName));
            return false;
        }
    }

    private boolean fail(String problem) {
        Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildReader::read", String.format("'%s', call %d: %s", fileName, numberOfCalls, problem));
        return false;
    }

    // The next byte, from 0 to 255; -1, with no message, at the end of the
    // file
    private int readUnsignedInt8() {
        if ( !readBytesChecked(input, oneByte) ) {
            return -1;
        }
        return oneByte[0] & 0xFF;
    }

    // -1, with a message, at the end of the file
    private int readByte() {
        final int value = readUnsignedInt8();
        if ( value < 0 ) {
            fail("the file ends inside a call");
        }
        return value;
    }

    // Results of readFlag
    private static final int FLAG_FALSE = 0;
    private static final int FLAG_TRUE = 1;
    private static final int FLAG_FAILED = -1;

    private int readFlag() {
        final int value = readByte();
        if ( value < 0 ) {
            return FLAG_FAILED;
        }
        if ( value != 0 && value != 1 ) {
            fail("a flag is neither 0 nor 1");
            return FLAG_FAILED;
        }
        return value == 1 ? FLAG_TRUE : FLAG_FALSE;
    }

    private boolean readInt(int[] value) {
        if ( !readBytesChecked(input, fourBytes) ) {
            return fail("the file ends inside a call");
        }
        value[0] = (int)FilePersistenceElement.byteArray2longLE(fourBytes, 0);
        return true;
    }

    private boolean readDouble(double[] values, int index) {
        if ( !readBytesChecked(input, eightBytes) ) {
            return fail("the file ends inside a call");
        }
        values[index] = FilePersistenceElement.byteArray2doubleLE(eightBytes, 0);
        return true;
    }

    // The bytes as the MGF reader takes them, each one as the character of
    // its ISO-8859-1 code; null, with a message, when the string can not be
    // read
    private String readString() {
        int[] length = {0};
        if ( !readInt(length) ) {
            return null;
        }
        if ( length[0] < 0 || length[0] > MgfSceneBuildFormat.MAXIMUM_STRING_BYTES ) {
            fail("string length out of range");
            return null;
        }
        byte[] characters = new byte[length[0]];
        if ( !readBytesChecked(input, characters) ) {
            fail("the file ends inside a string");
            return null;
        }
        String text = new String(characters, StandardCharsets.ISO_8859_1);
        final int end = text.indexOf('\0');
        return end < 0 ? text : text.substring(0, end);
    }

    // lobe[0] is null when the lobe is absent
    private boolean readLobe(PhongLobe[] lobe) {
        lobe[0] = null;
        final int present = readFlag();
        if ( present == FLAG_FAILED ) {
            return false;
        }
        if ( present == FLAG_FALSE ) {
            return true;
        }
        double[] values = new double[7];
        for ( int i = 0; i < 7; i++ ) {
            if ( !readDouble(values, i) ) {
                return false;
            }
        }
        lobe[0] = new PhongLobe(
            new ColorRgb(values[0], values[1], values[2]),
            new ColorRgb(values[3], values[4], values[5]),
            values[6]);
        return true;
    }

    private boolean readMaterial() {
        final String name = readString();
        if ( name == null ) {
            return false;
        }
        final int sided = readFlag();
        if ( sided == FLAG_FAILED ) {
            return false;
        }
        PhongLobe[] emission = {null};
        PhongLobe[] reflection = {null};
        PhongLobe[] transmission = {null};
        double[] refractionIndex = {0.0, 0.0};
        final boolean ok = readLobe(emission)
            && readLobe(reflection)
            && readLobe(transmission)
            && readDouble(refractionIndex, 0)
            && readDouble(refractionIndex, 1);
        if ( !ok ) {
            return false;
        }
        // The definition adopts the lobes
        final MgfMaterialDefinition definition = new MgfMaterialDefinition(
            name, emission[0], reflection[0], transmission[0],
            refractionIndex[0], refractionIndex[1], sided == FLAG_TRUE);
        builder.defineMaterial(definition);
        numberOfMaterials++;
        return true;
    }

    private boolean readVertexIndex(int[] vertexIndex) {
        if ( !readInt(vertexIndex) ) {
            return false;
        }
        if ( vertexIndex[0] < 0 || vertexIndex[0] >= numberOfVertices ) {
            return fail("vertex index out of range");
        }
        return true;
    }

    private boolean readVertex() {
        double[] values = new double[6];
        for ( int i = 0; i < 3; i++ ) {
            if ( !readDouble(values, i) ) {
                return false;
            }
        }
        final int hasNormal = readFlag();
        if ( hasNormal == FLAG_FAILED ) {
            return false;
        }
        if ( hasNormal == FLAG_TRUE ) {
            for ( int i = 3; i < 6; i++ ) {
                if ( !readDouble(values, i) ) {
                    return false;
                }
            }
        }
        final Vector3Dd point = new Vector3Dd(values[0], values[1], values[2]);
        if ( hasNormal == FLAG_TRUE ) {
            final Vector3Dd normal = new Vector3Dd(values[3], values[4], values[5]);
            builder.addVertex(point, normal);
        }
        else {
            builder.addVertex(point, null);
        }
        numberOfVertices++;
        return true;
    }

    private boolean readFace() {
        final int numberOfFaceVertices = readByte();
        if ( numberOfFaceVertices < 0 ) {
            return false;
        }
        if ( numberOfFaceVertices != 3 && numberOfFaceVertices != 4 ) {
            return fail("a face has neither 3 nor 4 vertices");
        }
        int[] vertexHandles = {-1, -1, -1, -1};
        int[] vertexIndex = {0};
        for ( int i = 0; i < numberOfFaceVertices; i++ ) {
            if ( !readVertexIndex(vertexIndex) ) {
                return false;
            }
            vertexHandles[i] = vertexIndex[0];
        }
        final int reversed = readFlag();
        if ( reversed == FLAG_FAILED ) {
            return false;
        }
        final int withBackFace = readFlag();
        if ( withBackFace == FLAG_FAILED ) {
            return false;
        }
        builder.addFace(numberOfFaceVertices, vertexHandles, reversed == FLAG_TRUE, withBackFace == FLAG_TRUE);
        return true;
    }

    private boolean readCall(int call) {
        switch ( call ) {
            case MgfSceneBuildFormat.CALL_BEGIN_SCENE:
                builder.beginScene();
                return true;
            case MgfSceneBuildFormat.CALL_DEFINE_MATERIAL:
                return readMaterial();
            case MgfSceneBuildFormat.CALL_SELECT_MATERIAL: {
                int[] materialHandle = {0};
                if ( !readInt(materialHandle) ) {
                    return false;
                }
                if ( materialHandle[0] < -1 || materialHandle[0] >= numberOfMaterials ) {
                    return fail("material handle out of range");
                }
                builder.selectMaterial(materialHandle[0]);
                return true;
            }
            case MgfSceneBuildFormat.CALL_BEGIN_SURFACE:
                builder.beginSurface();
                return true;
            case MgfSceneBuildFormat.CALL_END_SURFACE: {
                final String objectName = readString();
                if ( objectName == null ) {
                    return false;
                }
                builder.endSurface(objectName);
                return true;
            }
            case MgfSceneBuildFormat.CALL_BEGIN_OBJECT:
                builder.beginObject();
                return true;
            case MgfSceneBuildFormat.CALL_END_OBJECT:
                builder.endObject();
                return true;
            case MgfSceneBuildFormat.CALL_ADD_VERTEX:
                return readVertex();
            case MgfSceneBuildFormat.CALL_ADD_BACK_VERTEX: {
                int[] vertexIndex = {0};
                if ( !readVertexIndex(vertexIndex) ) {
                    return false;
                }
                builder.addBackVertex(vertexIndex[0]);
                return true;
            }
            case MgfSceneBuildFormat.CALL_ADD_FACE:
                return readFace();
            default:
                return fail("unknown call code");
        }
    }

    private boolean readCalls() {
        while ( true ) {
            final int call = readUnsignedInt8();
            if ( call < 0 ) {
                return fail("the file ends before the end of the scene");
            }
            numberOfCalls++;
            if ( call == MgfSceneBuildFormat.CALL_END_SCENE ) {
                builder.endScene();
                return true;
            }
            if ( !readCall(call) ) {
                return false;
            }
        }
    }
}
