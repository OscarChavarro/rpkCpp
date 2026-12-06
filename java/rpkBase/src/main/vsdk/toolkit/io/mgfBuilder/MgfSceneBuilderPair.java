package vsdk.toolkit.io.mgfBuilder;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
Gives every call to two scene builders, the primary one first. The results
are those of the primary builder, so the reader behaves as with the primary
builder alone. Used to build a scene and write its build file in one read.
Neither builder is owned.
*/
public final class MgfSceneBuilderPair implements MgfSceneBuilder {
    private final MgfSceneBuilder primary;
    private final MgfSceneBuilder secondary;

    public MgfSceneBuilderPair(MgfSceneBuilder inPrimary, MgfSceneBuilder inSecondary) {
        primary = inPrimary;
        secondary = inSecondary;
    }

    @Override
    public int defineMaterial(MgfMaterialDefinition definition) {
        final int result = primary.defineMaterial(definition);
        secondary.defineMaterial(definition);
        return result;
    }

    @Override
    public void selectMaterial(int materialHandle) {
        primary.selectMaterial(materialHandle);
        secondary.selectMaterial(materialHandle);
    }

    @Override
    public void beginSurface() {
        primary.beginSurface();
        secondary.beginSurface();
    }

    @Override
    public boolean endSurface(String objectName) {
        final boolean result = primary.endSurface(objectName);
        secondary.endSurface(objectName);
        return result;
    }

    @Override
    public boolean beginObject() {
        final boolean result = primary.beginObject();
        secondary.beginObject();
        return result;
    }

    @Override
    public int endObject() {
        final int result = primary.endObject();
        secondary.endObject();
        return result;
    }

    @Override
    public void beginScene() {
        primary.beginScene();
        secondary.beginScene();
    }

    @Override
    public void endScene() {
        primary.endScene();
        secondary.endScene();
    }

    @Override
    public int addVertex(Vector3Dd point, Vector3Dd normal) {
        final int result = primary.addVertex(point, normal);
        secondary.addVertex(point, normal);
        return result;
    }

    @Override
    public void addBackVertex(int vertexHandle) {
        primary.addBackVertex(vertexHandle);
        secondary.addBackVertex(vertexHandle);
    }

    @Override
    public void addFace(int numberOfVertices, int[] vertexHandles, boolean reversed, boolean withBackFace) {
        primary.addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
        secondary.addFace(numberOfVertices, vertexHandles, reversed, withBackFace);
    }
}
