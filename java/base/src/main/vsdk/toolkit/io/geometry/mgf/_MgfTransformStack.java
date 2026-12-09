package vsdk.toolkit.io.geometry.mgf;

/**
The stack of open "xf" transforms: the current one is the innermost, each
context keeps its arguments and its array, and previous links the enclosing
ones.
*/
public class _MgfTransformStack {
    private _MgfTransformContext current;

    public _MgfTransformStack()
    {
        current = null;
    }

    // The innermost open transform, or null when there is none
    public _MgfTransformContext getCurrent()
    {
        return current;
    }

    public void push(_MgfTransformContext transform)
    {
        transform.setPrevious(current);
        current = transform;
    }

    // Removes the innermost transform
    public void pop()
    {
        _MgfTransformContext popped = current;
        current = popped.getPrevious();
    }

    // Cumulative argument count of a context and the enclosing ones
    public static int argumentCountFor(_MgfTransformContext transform)
    {
        return transform == null ? 0 : transform.getArgumentCount();
    }
}
