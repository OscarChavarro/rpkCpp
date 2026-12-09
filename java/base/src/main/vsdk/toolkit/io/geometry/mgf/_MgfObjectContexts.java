package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

public class _MgfObjectContexts {
    private final ArrayList<String> objectNamesList; // Innermost object last

    public _MgfObjectContexts()
    {
        objectNamesList = new ArrayList<String>();
    }

    public int pushName(String name)
    {
        if ( !objectNamesList.add(name) ) {
            return MgfError.MGF_ERROR_OUT_OF_MEMORY;
        }
        return MgfError.MGF_OK;
    }

    public int popName()
    {
        int count = objectNamesList.size();
        if ( count < 1 ) {
            return MgfError.MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
        }
        objectNamesList.remove(count - 1);
        return MgfError.MGF_OK;
    }

    public void clear()
    {
        objectNamesList.clear();
    }

    public int getNumberOfOpenObjects()
    {
        return objectNamesList.size();
    }

    // Name of the innermost open object; there must be one
    public String getInnermostName()
    {
        return objectNamesList.get(objectNamesList.size() - 1);
    }
}
