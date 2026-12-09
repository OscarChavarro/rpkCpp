package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.common.logging.Logger;

/**
Everything the MGF reader keeps while it reads one scene: the inputs, the
MGF contexts (colors, materials, vertices, transforms, objects) and where
the geometry goes. It reports warnings at the position of the input being
read.
*/
public final class _MgfReaderState implements MgfWarningReporter {
    private final MgfReaderConfiguration configuration;
    private final _MgfInputStack inputs;
    private final _MgfGeometryAssembly geometry;
    private final _MgfMaterialSelection materialSelection;
    private final _MgfColorRegistry colors;
    private final _MgfMaterialRegistry materials;
    private final _MgfVertexRegistry vertices;
    private final _MgfObjectContexts objects;
    private final _MgfTransformStack transforms;

    public _MgfReaderState(MgfReaderConfiguration inConfiguration, MgfIncludeResolver includes, MgfSceneBuilder builder)
    {
        configuration = new MgfReaderConfiguration(inConfiguration);
        inputs = new _MgfInputStack(includes);
        geometry = new _MgfGeometryAssembly(builder);
        materialSelection = new _MgfMaterialSelection(inConfiguration.getInitialMaterialName(), inConfiguration.isInitialMaterialSided());
        colors = new _MgfColorRegistry();
        materials = new _MgfMaterialRegistry();
        vertices = new _MgfVertexRegistry();
        objects = new _MgfObjectContexts();
        transforms = new _MgfTransformStack();
    }

    public MgfReaderConfiguration getConfiguration()
    {
        return configuration;
    }

    public _MgfInputStack getInputs()
    {
        return inputs;
    }

    public _MgfGeometryAssembly getGeometry()
    {
        return geometry;
    }

    public _MgfMaterialSelection getMaterialSelection()
    {
        return materialSelection;
    }

    public _MgfColorRegistry getColors()
    {
        return colors;
    }

    public _MgfMaterialRegistry getMaterials()
    {
        return materials;
    }

    public _MgfVertexRegistry getVertices()
    {
        return vertices;
    }

    public _MgfObjectContexts getObjects()
    {
        return objects;
    }

    public _MgfTransformStack getTransforms()
    {
        return transforms;
    }

    @Override
    public void warning(String message)
    {
        _MgfInput input = inputs.getCurrent();
        Logger.reportMessage(null, Logger.WARNING, "", String.format("%s line %d: %s", input.getFileName(), input.getLineNumber(), message));
    }
}
