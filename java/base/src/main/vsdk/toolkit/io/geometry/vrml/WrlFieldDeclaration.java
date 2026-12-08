package vsdk.toolkit.io.geometry.vrml;


/* ENUM WrlFieldAccess: move to WrlFieldAccess.java */

enum WrlFieldAccess {
    WRL_FIELD,
    WRL_EXPOSED_FIELD,
    WRL_EVENT_IN,
    WRL_EVENT_OUT
}

/**
One declaration of a node interface: `field SFFloat radius 1`, `eventIn
SFBool set_bind`... Built-in and PROTO declarations of fields carry their
default value; EXTERNPROTO declarations carry none. The interface
declarations of a Script inside a PROTO body may be `IS`-mapped instead
(`eventIn SFBool clicked IS click`).
*/
public class WrlFieldDeclaration {
    private static final String[] ACCESS_NAMES = {
    "field", "exposedField", "eventIn", "eventOut"
};

    private WrlFieldAccess access;

    private WrlFieldTypeId type;

    private String name;

    private boolean withValue;

    private WrlFieldValue value;

    private String isTarget;

    public WrlFieldDeclaration()
    {
        this.access = WrlFieldAccess.WRL_FIELD;
        this.type = WrlFieldTypeId.WRL_UNKNOWN_FIELD_TYPE;
        this.name = new String();
        this.withValue = false;
        this.value = new WrlFieldValue();
        this.isTarget = new String();
        
    }

    public WrlFieldDeclaration(WrlFieldAccess inAccess, WrlFieldTypeId inType, String inName, boolean inWithValue, WrlFieldValue inValue, String inIsTarget)
    {
        this.access = inAccess;
        this.type = inType;
        this.name = inName;
        this.withValue = inWithValue;
        this.value = inValue;
        this.isTarget = inIsTarget;
        
    }

    public WrlFieldAccess getAccess()
    {
        return access;
    }

    public WrlFieldTypeId getType()
    {
        return type;
    }

    public String getName()
    {
        return name;
    }

    public boolean hasValue()
    {
        return withValue;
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

    /**
    Fields and exposedFields hold a value
    */
    public boolean holdsValue()
    {
        return access == WrlFieldAccess.WRL_FIELD || access == WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    eventIns and exposedFields receive events
    */
    public boolean receivesEvents()
    {
        return access == WrlFieldAccess.WRL_EVENT_IN || access == WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    eventOuts and exposedFields send events
    */
    public boolean sendsEvents()
    {
        return access == WrlFieldAccess.WRL_EVENT_OUT || access == WrlFieldAccess.WRL_EXPOSED_FIELD;
    }

    /**
    "field", "exposedField", "eventIn" or "eventOut"
    */
    public static String getAccessName(WrlFieldAccess access)
    {
        return ACCESS_NAMES[access.ordinal()];
    }
}
