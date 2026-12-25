#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/ProcessBuilder.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"

/**
Starts the command with its standard input inherited, as `popen(command,
"r")` does. DOS has no pipes: there the stream is never open.
*/
PipeInputStream::PipeInputStream(const char *commandRef):
    process(NULL)
{
#ifndef __TURBOC__
    if ( commandRef != NULL && commandRef[0] != '\0' ) {
        try {
            ProcessBuilder processBuilder(commandRef);
            processBuilder.redirectInput(ProcessBuilder::Redirect::INHERIT);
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

PipeInputStream::~PipeInputStream() {
    close();
}

BOOLEAN
PipeInputStream::isOpen() const {
    return process != NULL;
}

int
PipeInputStream::read() {
    if ( process == NULL ) {
        return -1;
    }
    return process->getInputStream()->read();
}

int
PipeInputStream::read(unsigned char *bufferRef, int offset, int length) {
    if ( process == NULL ) {
        return -1;
    }
    // As Java, a range outside the buffer reads nothing (the length of the
    // buffer is unknown here: only a null buffer and negative values)
    if ( bufferRef == NULL || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    return process->getInputStream()->read(bufferRef, offset, length);
}

void
PipeInputStream::close() {
    if ( process == NULL ) {
        return;
    }
    process->waitFor();
    delete process;
    process = NULL;
}

void
PipeInputStream::dispose() {
    close();
}
