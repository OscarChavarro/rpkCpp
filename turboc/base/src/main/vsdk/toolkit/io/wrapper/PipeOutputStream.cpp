#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/ProcessBuilder.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"

/**
Starts the command with its standard output inherited, as `popen(command,
"w")` does. DOS has no pipes: there the stream is never open.
*/
PipeOutputStream::PipeOutputStream(const char *commandRef):
    process(NULL)
{
#ifndef __TURBOC__
    if ( commandRef != NULL && commandRef[0] != '\0' ) {
        try {
            ProcessBuilder processBuilder(commandRef);
            processBuilder.redirectOutput(ProcessBuilder::Redirect::INHERIT);
            process = processBuilder.start();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            process = NULL;
        }
#endif
    }
#endif
}

PipeOutputStream::~PipeOutputStream() {
    close();
}

BOOLEAN
PipeOutputStream::isOpen() const {
    return process != NULL;
}

void
PipeOutputStream::write(int value) {
    if ( process != NULL ) {
        process->getOutputStream()->write(value);
    }
}

void
PipeOutputStream::write(const unsigned char *bufferRef, int offset, int length) {
    // As Java, a range outside the buffer writes nothing (the length of the
    // buffer is unknown here: only a null buffer and negative values)
    if ( bufferRef == NULL || offset < 0 || length <= 0 ) {
        return;
    }
    if ( process != NULL ) {
        process->getOutputStream()->write(bufferRef, offset, length);
    }
}

void
PipeOutputStream::flush() {
    if ( process != NULL ) {
        process->getOutputStream()->flush();
    }
}

void
PipeOutputStream::close() {
    if ( process == NULL ) {
        return;
    }
    process->waitFor();
    delete process;
    process = NULL;
}

void
PipeOutputStream::dispose() {
    close();
}
