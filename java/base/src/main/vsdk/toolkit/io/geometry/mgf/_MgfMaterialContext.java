package vsdk.toolkit.io.geometry.mgf;

/**
An MGF material context ("m"): a material, and a counter of its changes
since the faces last used it, which tells the reader when the scene builder
needs a new definition
*/
public class _MgfMaterialContext {
    private MgfMaterial material;
    private int clock;

    public _MgfMaterialContext()
    {
        material = new MgfMaterial();
        clock = 0;
    }

    public _MgfMaterialContext(MgfMaterial inMaterial, int inClock)
    {
        material = new MgfMaterial(inMaterial);
        clock = inClock;
    }

    // This context takes the material and the clock of another, as the C++
    // assignment does
    public void assign(_MgfMaterialContext other)
    {
        material = new MgfMaterial(other.material);
        clock = other.clock;
    }

    // The material to change; markChanged() counts the change
    public MgfMaterial getMaterial()
    {
        return material;
    }

    // The context takes another material: one change more
    public void replaceMaterial(MgfMaterial value)
    {
        material = new MgfMaterial(value);
        clock++;
    }

    public int getClock()
    {
        return clock;
    }

    public void markChanged()
    {
        clock++;
    }

    // The faces use the material as it is
    public void markUsed()
    {
        clock = 0;
    }
}
