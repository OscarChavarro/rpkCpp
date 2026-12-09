package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

/**
An open "xf" entity: its arguments, its arrays and the cumulative
transform of it and the enclosing ones
*/
public class _MgfTransformContext {
    // The arguments of this "xf" entity (without the entity name), as written;
    // an array "-a n" is applied as the iteration "-i counter"
    private final ArrayList<String> arguments;
    private final _MgfTransformArray array;
    private final short argumentCount; // Arguments of this context and the enclosing ones
    private _MgfTransform transform; // Cumulative transformation
    private boolean reversed; // The transform mirrors: faces are reversed
    private long id; // Unique transform id
    private _MgfTransformContext previous; // Enclosing transformation context

    // @param inArray null when the entity has no arrays
    public _MgfTransformContext(ArrayList<String> inArguments, _MgfTransformArray inArray, short inArgumentCount)
    {
        arguments = new ArrayList<String>(inArguments);
        array = inArray;
        argumentCount = inArgumentCount;
        transform = new _MgfTransform();
        reversed = false;
        id = 0;
        previous = null;
    }

    public ArrayList<String> getArguments()
    {
        return arguments;
    }

    public _MgfTransformArray getArray()
    {
        return array;
    }

    public short getArgumentCount()
    {
        return argumentCount;
    }

    public _MgfTransform getTransform()
    {
        return transform;
    }

    public boolean isReversed()
    {
        return reversed;
    }

    public long getId()
    {
        return id;
    }

    public void setTransform(_MgfTransform inTransform, boolean inReversed, long inId)
    {
        transform = new _MgfTransform(inTransform);
        reversed = inReversed;
        id = inId;
    }

    public _MgfTransformContext getPrevious()
    {
        return previous;
    }

    public void setPrevious(_MgfTransformContext context)
    {
        previous = context;
    }
}
