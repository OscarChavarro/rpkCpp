package vsdk.toolkit.io.geometry.vrml;


/**
A field written in a node body: `radius 2`, or inside a PROTO body
`radius IS size` (then it has no value, but the name of the interface
field it is mapped to). It may also map an event (`set_x IS y`).
*/
public class WrlNodeField {
    private String name;

    private WrlFieldValue value;

    private String isTarget;

    public WrlNodeField()
    {
        this.name = new String();
        this.value = new WrlFieldValue();
        this.isTarget = new String();
        
    }

    public WrlNodeField(String inName, WrlFieldValue inValue)
    {
        this.name = inName;
        this.value = inValue;
        this.isTarget = new String();
        
    }

    public WrlNodeField(String inName, String inIsTarget)
    {
        this.name = inName;
        this.value = new WrlFieldValue();
        this.isTarget = inIsTarget;
        
    }

    public String getName()
    {
        return name;
    }

    public WrlFieldValue getValue()
    {
        return value;
    }

    public boolean isMapped()
    {
        return !isTarget.isEmpty();
    }

    public String getIsTarget()
    {
        return isTarget;
    }
}
