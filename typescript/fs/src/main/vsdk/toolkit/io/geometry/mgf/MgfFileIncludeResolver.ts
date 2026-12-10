import { IOException } from "@vitral/base/java/io/IOException";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { MgfIncludeResolver } from "@vitral/base/vsdk/toolkit/io/geometry/mgf/MgfIncludeResolver";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";
import { GzipPersistenceElement } from "../../GzipPersistenceElement.js";

/**
Included MGF files from the local file system. A gzip file, known by its
magic number and not by its name, is read inflated.

TypeScript port note: it reaches the file system, so it is in `@vitral/fs`,
while the rest of the reader is in `@vitral/base`.
*/
export class MgfFileIncludeResolver extends MgfIncludeResolver {
    public open(name: string): PersistenceElement | null {
        let file: FilePersistenceElement;
        try {
            file = FilePersistenceElement.open(name, "read");
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            Logger.reportMessage(this, Logger.ERROR, "open", `Can't open file '${name}' for reading`);
            return null;
        }
        if (GzipPersistenceElement.startsWithGzipMagic(file)) {
            return GzipPersistenceElement.of(file);
        }
        return file;
    }
}
