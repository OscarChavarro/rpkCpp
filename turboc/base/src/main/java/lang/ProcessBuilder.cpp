#include <stdio.h>
#ifndef __TURBOC__
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/IOException.h"
#include "java/lang/IllegalThreadStateException.h"
#include "java/lang/ProcessBuilder.h"

const ProcessBuilder::Redirect ProcessBuilder::Redirect::PIPE(TRUE);
const ProcessBuilder::Redirect ProcessBuilder::Redirect::INHERIT(FALSE);

#ifndef __TURBOC__

// The standard output of a child process, or an empty stream
class ProcessInputStream : public InputStream {
  private:
    /// OWN: C stream opened by this object; closed with `fclose` in `close`, called by the
    /// destructor.
    FILE *handle;

  public:
    explicit ProcessInputStream(int fd) : handle(fd >= 0 ? fdopen(fd, "r") : NULL) {}

    virtual ~ProcessInputStream()
    {
        close();
    }

    virtual int
    read()
    {
        return handle == NULL ? -1 : fgetc(handle);
    }

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int
    read(unsigned char *bufferRef, int offset, int length)
    {
        if ( handle == NULL || bufferRef == NULL || offset < 0 || length < 0 ) {
            return -1;
        }
        if ( length == 0 ) {
            return 0;
        }
        int count = ((int)(fread(&bufferRef[offset], 1, ((size_t)(length)), handle)));
        if ( count == 0 && feof(handle) ) {
            return -1;
        }
        return count;
    }

    virtual void
    close()
    {
        if ( handle != NULL ) {
            fclose(handle);
            handle = NULL;
        }
    }
private:
    // Not copyable: declared and not defined
    ProcessInputStream(const ProcessInputStream&);
    ProcessInputStream& operator=(const ProcessInputStream&);
};

// The standard input of a child process, or a stream that discards
class ProcessOutputStream : public OutputStream {
  private:
    /// OWN: C stream opened by this object; closed with `fclose` in `close`, called by the
    /// destructor.
    FILE *handle;

  public:
    explicit ProcessOutputStream(int fd) : handle(fd >= 0 ? fdopen(fd, "w") : NULL) {}

    virtual ~ProcessOutputStream()
    {
        close();
    }

    virtual void
    write(int value)
    {
        if ( handle != NULL ) {
            fputc(value & 0xFF, handle);
        }
    }

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual void
    write(const unsigned char *bufferRef, int offset, int length)
    {
        if ( handle != NULL && bufferRef != NULL && offset >= 0 && length > 0 ) {
            fwrite(bufferRef + offset, 1, ((size_t)(length)), handle);
        }
    }

    virtual void
    flush()
    {
        if ( handle != NULL ) {
            fflush(handle);
        }
    }

    virtual void
    close()
    {
        if ( handle != NULL ) {
            fclose(handle);
            handle = NULL;
        }
    }
private:
    // Not copyable: declared and not defined
    ProcessOutputStream(const ProcessOutputStream&);
    ProcessOutputStream& operator=(const ProcessOutputStream&);
};

// A child process of `/bin/sh -c`
class ShellProcess : public Process {
  private:
    pid_t pid;
    BOOLEAN ended;
    int exitCode;
    ProcessInputStream input;
    ProcessOutputStream output;

  public:
    ShellProcess(pid_t inPid, int outputFd, int inputFd) :
        pid(inPid), ended(FALSE), exitCode(-1), input(outputFd), output(inputFd)
    {
    }

    virtual ~ShellProcess()
    {
        waitFor();
    }

    /// BORROW (return): stream inside this process; valid while it lives; never deleted by the
    /// caller.
    virtual InputStream *
    getInputStream()
    {
        return &input;
    }

    /// BORROW (return): stream inside this process; valid while it lives; never deleted by the
    /// caller.
    virtual OutputStream *
    getOutputStream()
    {
        return &output;
    }

    virtual int
    waitFor()
    {
        // As pclose: the process sees the end of its input
        output.close();
        input.close();
        if ( !ended ) {
            int status = 0;
            pid_t result;
            do {
                result = waitpid(pid, &status, 0);
            } while ( result < 0 && errno == EINTR );
            ended = TRUE;
            if ( result == pid && WIFEXITED(status) ) {
                exitCode = WEXITSTATUS(status);
            }
            else if ( result == pid && WIFSIGNALED(status) ) {
                exitCode = 128 + WTERMSIG(status);
            }
        }
        return exitCode;
    }

    virtual int
    exitValue()
    {
        if ( !ended ) {
            int status = 0;
            pid_t result = waitpid(pid, &status, WNOHANG);
            if ( result == 0 ) {
                throw IllegalThreadStateException("process has not exited");
            }
            ended = TRUE;
            if ( result == pid && WIFEXITED(status) ) {
                exitCode = WEXITSTATUS(status);
            }
            else if ( result == pid && WIFSIGNALED(status) ) {
                exitCode = 128 + WTERMSIG(status);
            }
        }
        return exitCode;
    }

    virtual void
    destroy()
    {
        if ( !ended ) {
            kill(pid, SIGTERM);
        }
    }
};

// The pipe ends are not inherited by the other processes started later
/// BORROW: `fdsRef`: valid during the call; never deleted here.
static void
closeOnExec(int fdsRef[2])
{
    if ( fdsRef[0] >= 0 ) {
        fcntl(fdsRef[0], F_SETFD, FD_CLOEXEC);
    }
    if ( fdsRef[1] >= 0 ) {
        fcntl(fdsRef[1], F_SETFD, FD_CLOEXEC);
    }
}

/// BORROW: `fdsRef`: valid during the call; never deleted here.
static void
closePipe(int fdsRef[2])
{
    if ( fdsRef[0] >= 0 ) {
        ::close(fdsRef[0]);
    }
    if ( fdsRef[1] >= 0 ) {
        ::close(fdsRef[1]);
    }
}

#endif

ProcessBuilder::ProcessBuilder(const String &command) :
    commandLine(command), inputPipe(TRUE), outputPipe(TRUE)
{
}

ProcessBuilder &
ProcessBuilder::redirectInput(const Redirect &source)
{
    inputPipe = source.equals(Redirect::PIPE);
    return *this;
}

ProcessBuilder &
ProcessBuilder::redirectOutput(const Redirect &destination)
{
    outputPipe = destination.equals(Redirect::PIPE);
    return *this;
}

Process *
ProcessBuilder::start()
{
    if ( commandLine.isEmpty() ) {
        throw IOException("ProcessBuilder: empty command");
    }
#ifdef __TURBOC__
    throw IOException("ProcessBuilder: DOS has no pipes");
    return NULL;
#else
    int toChild[2] = { -1, -1 };
    int fromChild[2] = { -1, -1 };
    if ( (inputPipe && pipe(toChild) != 0) || (outputPipe && pipe(fromChild) != 0) ) {
        closePipe(toChild);
        closePipe(fromChild);
        throw IOException("ProcessBuilder: cannot create a pipe");
    }
    closeOnExec(toChild);
    closeOnExec(fromChild);
    // The streams of this process may have pending output: the child
    // would write it again
    fflush(NULL);
    pid_t pid = fork();
    if ( pid < 0 ) {
        closePipe(toChild);
        closePipe(fromChild);
        throw IOException("ProcessBuilder: cannot start a process");
    }
    if ( pid == 0 ) {
        if ( inputPipe ) {
            dup2(toChild[0], STDIN_FILENO);
        }
        if ( outputPipe ) {
            dup2(fromChild[1], STDOUT_FILENO);
        }
        closePipe(toChild);
        closePipe(fromChild);
        execl("/bin/sh", "sh", "-c", commandLine.c_str(), ((char *)(NULL)));
        _exit(127);
    }
    if ( inputPipe ) {
        ::close(toChild[0]);
    }
    if ( outputPipe ) {
        ::close(fromChild[1]);
    }
    return new ShellProcess(pid, outputPipe ? fromChild[0] : -1, inputPipe ? toChild[1] : -1);
#endif
}
