#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfFileIncludeResolver.h"

PersistenceElement *
MgfFileIncludeResolver::open(const String &name) {
    FilePersistenceElement *file = FilePersistenceElement::open(name.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == NULL ) {
        // C++ port note: no String::format: the message is concatenated
        Logger::reportMessage("MgfFileIncludeResolver", Logger::ERROR, "open",
            String("Can't open file '") + name + "' for reading");
        return NULL;
    }
    if ( GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return GzipPersistenceElement::of(file);
    }
    return file;
}
