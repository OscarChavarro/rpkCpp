#include "java/io/IOException.h"
#include "java/lang/ProcessBuilder.h"
#include "vsdk/toolkit/io/wrapper/PipeInputStream.h"

/**
Starts the command with its standard input inherited, as `popen(command,
"r")` does.
*/
PipeInputStream::PipeInputStream(const char *command):
    process(nullptr)
{
    if ( command != nullptr && command[0] != '\0' ) {
        try {
            java::ProcessBuilder processBuilder(command);
            processBuilder.redirectInput(java::ProcessBuilder::Redirect::INHERIT);
            process = processBuilder.start();
        }
        catch ( const java::IOException & ) {
            process = nullptr;
        }
    }
}

PipeInputStream::~PipeInputStream() {
    close();
}

bool
PipeInputStream::isOpen() const {
    return process != nullptr;
}

int
PipeInputStream::read() {
    if ( process == nullptr ) {
        return -1;
    }
    return process->getInputStream()->read();
}

int
PipeInputStream::read(unsigned char *buffer, int offset, int length) {
    if ( process == nullptr ) {
        return -1;
    }
    // As Java, a range outside the buffer reads nothing (the length of the
    // buffer is unknown here: only a null buffer and negative values)
    if ( buffer == nullptr || offset < 0 || length < 0 ) {
        return -1;
    }
    if ( length == 0 ) {
        return 0;
    }
    return process->getInputStream()->read(buffer, offset, length);
}

void
PipeInputStream::close() {
    if ( process == nullptr ) {
        return;
    }
    process->waitFor();
    delete process;
    process = nullptr;
}

void
PipeInputStream::dispose() {
    close();
}
