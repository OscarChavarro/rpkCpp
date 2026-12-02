#ifndef __PROCESS_BUILDER__
#define __PROCESS_BUILDER__

#include "java/lang/Process.h"
#include "java/lang/String.h"

namespace java {

/**
Emulation of `java.lang.ProcessBuilder`. Deviation: the command is one
command line, run by `/bin/sh -c` (Java takes the program and its
arguments as separate strings).
*/
class ProcessBuilder {
  public:
    /**
    Emulation of `ProcessBuilder.Redirect`: where a standard stream of the
    process goes.
    */
    class Redirect {
      private:
        bool pipe;

        explicit Redirect(bool inPipe) : pipe(inPipe) {}

      public:
        /// A pipe to the `Process` streams (the default)
        static const Redirect PIPE;

        /// The same stream as this process
        static const Redirect INHERIT;

        bool
        equals(const Redirect &other) const
        {
            return pipe == other.pipe;
        }
    };

  private:
    String commandLine;
    bool inputPipe;
    bool outputPipe;

  public:
    explicit ProcessBuilder(const String &command);

    /**
    Sets where the standard input of the process comes from.
    */
    ProcessBuilder &redirectInput(const Redirect &source);

    /**
    Sets where the standard output of the process goes.
    */
    ProcessBuilder &redirectOutput(const Redirect &destination);

    /**
    Starts the command (its standard error is always inherited).
    @return the new process, owned by the caller
    @throws IOException when the process cannot be started
    */
    Process *start();
};

}

#endif
