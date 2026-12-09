package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.io.PersistenceElement;

/**
Where the MGF reader gets the files that an "i" entity names. The reader
itself never opens anything: an application gives a resolver over files,
memory or a network. Names are resolved by the reader, with `resolve`,
before `open`.
*/
public abstract class MgfIncludeResolver {
    /**
    @param name a resolved name
    @return the data, to be closed by the caller, or null when it can not
    be had
    */
    public abstract PersistenceElement open(String name);

    /**
    The name relative to the folder of the file that includes it (MGF
    paths use '/'); a name included from a file without folder is kept
    */
    public static String resolve(String name, String includingName)
    {
        int slashIndex = includingName.lastIndexOf('/');
        if ( slashIndex < 0 ) {
            return name;
        }
        return includingName.substring(0, slashIndex + 1) + name;
    }
}
