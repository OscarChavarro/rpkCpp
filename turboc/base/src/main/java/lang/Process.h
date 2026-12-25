#ifndef __PROCESS__
#define __PROCESS__

#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"

/**
Emulation of `java.lang.Process`: a child process started by
`ProcessBuilder.start`. The caller owns it; deleting it closes its streams
and waits for the process, as `pclose` does.
*/
class Process {
  private:
    Process(const Process &);
    Process &operator=(const Process &);

  protected:
    Process() {}

  public:
    virtual ~Process() {}

    /**
    @return the standard output of the process (an empty stream when it
    is not redirected to a pipe)
    */
    /// BORROW (return): stream inside this process; valid while it lives; never deleted by the
    /// caller.
    virtual InputStream *getInputStream() = 0;

    /**
    @return the standard input of the process (a stream that discards
    its bytes when it is not redirected to a pipe)
    */
    /// BORROW (return): stream inside this process; valid while it lives; never deleted by the
    /// caller.
    virtual OutputStream *getOutputStream() = 0;

    /**
    Waits for the process to end.
    @return its exit value
    */
    virtual int waitFor() = 0;

    /**
    @return the exit value of the ended process
    @throws IllegalThreadStateException when the process has not ended
    */
    virtual int exitValue() = 0;

    /**
    Kills the process.
    */
    virtual void destroy() = 0;
};

#endif
