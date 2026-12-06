package vsdk.toolkit.io.context;

import vsdk.toolkit.io.mgfBuilder.MgfSceneBuilder;

public class GeometryAssemblyContext {
    public String currentVertexName; // Empty when the current vertex is unnamed
    public String currentObjectName; // Empty when there is none
    public boolean inSurface;
    public boolean inComplex;

    // Receives the vertices, faces, surfaces and objects read (not owned)
    public MgfSceneBuilder sceneBuilder;

    public GeometryAssemblyContext() {
        currentVertexName = "";
        currentObjectName = "";
        inSurface = false;
        inComplex = false;
        sceneBuilder = null;
    }
}
