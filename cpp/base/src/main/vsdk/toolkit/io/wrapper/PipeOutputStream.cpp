#include "java/io/IOException.h"
#include "java/lang/ProcessBuilder.h"
#include "vsdk/toolkit/io/wrapper/PipeOutputStream.h"

/**
Starts the command with its standard output inherited, as `popen(command,
"w")` does.
*/
PipeOutputStream::PipeOutputStream(const char *command):
    process(nullptr)
{
    if ( command != nullptr && command[0] != '\0' ) {
        try {
            java::ProcessBuilder processBuilder(command);
            processBuilder.redirectOutput(java::ProcessBuilder::Redirect::INHERIT);
            process = processBuilder.start();
        }
        catch ( const java::IOException & ) {
            process = nullptr;
        }
    }
}

PipeOutputStream::~PipeOutputStream() {
    close();
}

bool
PipeOutputStream::isOpen() const {
    return process != nullptr;
}

void
PipeOutputStream::write(int value) {
    if ( process != nullptr ) {
        process->getOutputStream()->write(value);
    }
}

void
PipeOutputStream::write(const unsigned char *buffer, int offset, int length) {
    // As Java, a range outside the buffer writes nothing (the length of the
    // buffer is unknown here: only a null buffer and negative values)
    if ( buffer == nullptr || offset < 0 || length <= 0 ) {
        return;
    }
    if ( process != nullptr ) {
        process->getOutputStream()->write(buffer, offset, length);
    }
}

void
PipeOutputStream::flush() {
    if ( process != nullptr ) {
        process->getOutputStream()->flush();
    }
}

void
PipeOutputStream::close() {
    if ( process == nullptr ) {
        return;
    }
    process->waitFor();
    delete process;
    process = nullptr;
}

void
PipeOutputStream::dispose() {
    close();
}
