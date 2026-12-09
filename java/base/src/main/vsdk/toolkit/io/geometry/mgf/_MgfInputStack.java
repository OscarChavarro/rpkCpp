package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.io.PersistenceElement;

/**
The inputs being read: the scene and the files it includes, innermost
current. Each input gets an id of its own.
*/
public class _MgfInputStack {
    private _MgfInput current;
    private int lastInputId;
    private final MgfIncludeResolver includeResolver;

    // @param inIncludeResolver opens the files of "i" entities (not owned); null when there is none
    public _MgfInputStack(MgfIncludeResolver inIncludeResolver)
    {
        current = null;
        lastInputId = 0;
        includeResolver = inIncludeResolver;
    }

    // The input being read, or null when there is none
    public _MgfInput getCurrent()
    {
        return current;
    }

    public MgfIncludeResolver getIncludeResolver()
    {
        return includeResolver;
    }

    // Reads the given input next, until it is popped
    public void push(String fileName, PersistenceElement source, boolean ownsSource)
    {
        current = new _MgfInput(fileName, source, ownsSource, ++lastInputId, current);
    }

    // Closes the current input; the one that included it is read again
    public void pop()
    {
        if ( current == null ) {
            return;
        }
        _MgfInput closed = current;
        current = closed.getPrevious();
        closed.close();
    }
}
