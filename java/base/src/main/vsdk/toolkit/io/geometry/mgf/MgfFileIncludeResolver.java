package vsdk.toolkit.io.geometry.mgf;

import java.io.File;
import java.io.IOException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.GzipPersistenceElement;
import vsdk.toolkit.io.PersistenceElement;

/**
Included MGF files from the local file system. A gzip file, known by its
magic number and not by its name, is read inflated.
*/
public final class MgfFileIncludeResolver extends MgfIncludeResolver {
    @Override
    public PersistenceElement open(String name)
    {
        FilePersistenceElement file;
        try {
            file = new FilePersistenceElement(new File(name), FilePersistenceElement.Mode.READ);
        }
        catch ( IOException e ) {
            Logger.reportMessage(this, Logger.ERROR, "open",
                String.format("Can't open file '%s' for reading", name));
            return null;
        }
        if ( GzipPersistenceElement.startsWithGzipMagic(file) ) {
            return GzipPersistenceElement.of(file);
        }
        return file;
    }
}
