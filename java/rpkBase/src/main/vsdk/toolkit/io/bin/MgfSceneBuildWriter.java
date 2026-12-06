package vsdk.toolkit.io.bin;

import java.io.ByteArrayOutputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.PhongLobe;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.mgfBuilder.MgfMaterialDefinition;
import vsdk.toolkit.io.mgfBuilder.MgfSceneBuilder;

/**
A scene builder that builds the scene build file (MgfSceneBuildFormat) of
the calls it receives, in memory; save writes it. Its results follow the
MgfSceneBuilder contract for a builder without a nesting limit, so it can
also be the only builder of a reader.
*/
public final class MgfSceneBuildWriter implements MgfSceneBuilder {
    private final ByteArrayOutputStream bytes;
    private int numberOfMaterials;
    private int numberOfVertices;

    // For the results: faces of the open surface, and geometries kept at each
    // open object level (the top level first)
    private int facesInSurface;
    private final ArrayList<Integer> geometriesPerLevel;

    public MgfSceneBuildWriter() {
        bytes = new ByteArrayOutputStream();
        numberOfMaterials = 0;
        numberOfVertices = 0;
        facesInSurface = 0;
        geometriesPerLevel = new ArrayList<>();
        FilePersistenceElement.writeBytes(bytes, MgfSceneBuildFormat.MAGIC, 16);
        writeInt(MgfSceneBuildFormat.VERSION);
    }

    /**
    Writes the file; false, with a message, when it can not
    */
    public boolean save(String fileName) {
        FileOutputStream output;
        try {
            output = new FileOutputStream(fileName);
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildWriter::save", String.format("Could not open output file '%s'", fileName));
            return false;
        }
        try {
            output.write(bytes.toByteArray(), 0, bytes.size());
            output.close();
        }
        catch ( IOException e ) {
            Logger.reportMessage(null, Logger.ERROR, "MgfSceneBuildWriter::save", String.format("Could not write output file '%s'", fileName));
            return false;
        }
        return true;
    }

    private void writeByte(int value) {
        byte[] data = {(byte)value};
        FilePersistenceElement.writeBytes(bytes, data, 1);
    }

    private void writeInt(int value) {
        try {
            FilePersistenceElement.writeInt32LE(bytes, value);
        }
        catch ( Exception e ) {
            // A ByteArrayOutputStream does not fail
        }
    }

    private void writeCall(int call) {
        writeByte(call);
    }

    private void writeFlag(boolean value) {
        writeByte(value ? 1 : 0);
    }

    // The exact bits of the value, as C++ copies them
    private void writeDouble(double value) {
        try {
            FilePersistenceElement.writeInt64LE(bytes, Double.doubleToRawLongBits(value));
        }
        catch ( Exception e ) {
            // A ByteArrayOutputStream does not fail
        }
    }

    // The MGF reader takes each byte of the file as the character of its
    // ISO-8859-1 code, so that encoding gives back the bytes of the file, as
    // C++ writes them; as there, the text ends at its first null character
    private void writeString(String text) {
        final int end = text.indexOf('\0');
        final String written = end < 0 ? text : text.substring(0, end);
        byte[] characters = written.getBytes(StandardCharsets.ISO_8859_1);
        writeInt(characters.length);
        FilePersistenceElement.writeBytes(bytes, characters, characters.length);
    }

    private void writeLobe(PhongLobe lobe) {
        writeFlag(lobe != null);
        if ( lobe == null ) {
            return;
        }
        ColorRgb diffuse = lobe.getDiffuse();
        ColorRgb nonDiffuse = lobe.getNonDiffuse();
        writeDouble(diffuse.getR());
        writeDouble(diffuse.getG());
        writeDouble(diffuse.getB());
        writeDouble(nonDiffuse.getR());
        writeDouble(nonDiffuse.getG());
        writeDouble(nonDiffuse.getB());
        writeDouble(lobe.getExponent());
    }

    @Override
    public int defineMaterial(MgfMaterialDefinition definition) {
        writeCall(MgfSceneBuildFormat.CALL_DEFINE_MATERIAL);
        writeString(definition.getName());
        writeFlag(definition.isSided());
        writeLobe(definition.getEmission());
        writeLobe(definition.getReflection());
        writeLobe(definition.getTransmission());
        writeDouble(definition.getRefractionIndexReal());
        writeDouble(definition.getRefractionIndexImaginary());
        numberOfMaterials++;
        return numberOfMaterials - 1;
    }

    @Override
    public void selectMaterial(int materialHandle) {
        writeCall(MgfSceneBuildFormat.CALL_SELECT_MATERIAL);
        writeInt(materialHandle);
    }

    @Override
    public void beginSurface() {
        writeCall(MgfSceneBuildFormat.CALL_BEGIN_SURFACE);
        facesInSurface = 0;
    }

    @Override
    public boolean endSurface(String objectName) {
        writeCall(MgfSceneBuildFormat.CALL_END_SURFACE);
        writeString(objectName);
        final boolean kept = facesInSurface > 0;
        facesInSurface = 0;
        if ( kept && geometriesPerLevel.size() > 0 ) {
            final int top = geometriesPerLevel.size() - 1;
            geometriesPerLevel.set(top, geometriesPerLevel.get(top) + 1);
        }
        return kept;
    }

    @Override
    public boolean beginObject() {
        writeCall(MgfSceneBuildFormat.CALL_BEGIN_OBJECT);
        geometriesPerLevel.add(0);
        return true;
    }

    @Override
    public int endObject() {
        writeCall(MgfSceneBuildFormat.CALL_END_OBJECT);
        if ( geometriesPerLevel.size() <= 1 ) {
            if ( geometriesPerLevel.size() == 1 ) {
                geometriesPerLevel.set(0, 0);
            }
            return OBJECT_STACK_UNDERFLOW;
        }
        final int top = geometriesPerLevel.size() - 1;
        final boolean hadGeometry = geometriesPerLevel.get(top) > 0;
        geometriesPerLevel.remove(top);
        if ( !hadGeometry ) {
            return OBJECT_CLOSED_EMPTY;
        }
        geometriesPerLevel.set(top - 1, geometriesPerLevel.get(top - 1) + 1);
        return OBJECT_CLOSED_WITH_GEOMETRY;
    }

    @Override
    public void beginScene() {
        writeCall(MgfSceneBuildFormat.CALL_BEGIN_SCENE);
        geometriesPerLevel.clear();
        geometriesPerLevel.add(0);
    }

    @Override
    public void endScene() {
        writeCall(MgfSceneBuildFormat.CALL_END_SCENE);
    }

    @Override
    public int addVertex(Vector3Dd point, Vector3Dd normal) {
        writeCall(MgfSceneBuildFormat.CALL_ADD_VERTEX);
        writeDouble(point.x());
        writeDouble(point.y());
        writeDouble(point.z());
        writeFlag(normal != null);
        if ( normal != null ) {
            writeDouble(normal.x());
            writeDouble(normal.y());
            writeDouble(normal.z());
        }
        numberOfVertices++;
        return numberOfVertices - 1;
    }

    @Override
    public void addBackVertex(int vertexHandle) {
        writeCall(MgfSceneBuildFormat.CALL_ADD_BACK_VERTEX);
        writeInt(vertexHandle);
    }

    @Override
    public void addFace(int numberOfFaceVertices, int[] vertexHandles, boolean reversed, boolean withBackFace) {
        writeCall(MgfSceneBuildFormat.CALL_ADD_FACE);
        writeByte(numberOfFaceVertices);
        for ( int i = 0; i < numberOfFaceVertices; i++ ) {
            writeInt(vertexHandles[i]);
        }
        writeFlag(reversed);
        writeFlag(withBackFace);
        facesInSurface++;
    }
}
