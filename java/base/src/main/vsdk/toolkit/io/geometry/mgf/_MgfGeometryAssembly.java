package vsdk.toolkit.io.geometry.mgf;

/**
Where the geometry read goes: the scene builder, and the surface and object
being built
*/
public class _MgfGeometryAssembly {
    private final MgfSceneBuilder sceneBuilder;
    private String currentObjectName;
    private boolean inSurface;
    private boolean inComplex;

    public _MgfGeometryAssembly(MgfSceneBuilder inSceneBuilder)
    {
        sceneBuilder = inSceneBuilder;
        currentObjectName = "";
        inSurface = false;
        inComplex = false;
    }

    // Receives the vertices, faces, surfaces and objects read (not owned)
    public MgfSceneBuilder getSceneBuilder()
    {
        return sceneBuilder;
    }

    // The name given to the surface being built; empty when there is none
    public String getCurrentObjectName()
    {
        return currentObjectName;
    }

    public void setCurrentObjectName(String name)
    {
        currentObjectName = name;
    }

    // A surface is open in the scene builder
    public boolean isInSurface()
    {
        return inSurface;
    }

    public void setInSurface(boolean value)
    {
        inSurface = value;
    }

    // The faces of a primitive are being given
    public boolean isInComplex()
    {
        return inComplex;
    }

    public void setInComplex(boolean value)
    {
        inComplex = value;
    }
}
