#include <cerrno>
#include <csignal>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "java/io/IOException.h"
#include "java/lang/IllegalThreadStateException.h"
#include "java/lang/ProcessBuilder.h"

namespace java {

const ProcessBuilder::Redirect ProcessBuilder::Redirect::PIPE(true);
const ProcessBuilder::Redirect ProcessBuilder::Redirect::INHERIT(false);

namespace {

// The standard output of a child process, or an empty stream
class ProcessInputStream : public InputStream {
  private:
    FILE *handle;

  public:
    explicit ProcessInputStream(int fd) : handle(fd >= 0 ? fdopen(fd, "r") : nullptr) {}

    ~ProcessInputStream() override
    {
        close();
    }

    int
    read() override
    {
        return handle == nullptr ? -1 : std::fgetc(handle);
    }

    int
    read(unsigned char *buffer, int offset, int length) override
    {
        if ( handle == nullptr || buffer == nullptr || offset < 0 || length < 0 ) {
            return -1;
        }
        if ( length == 0 ) {
            return 0;
        }
        int count = static_cast<int>(std::fread(&buffer[offset], 1, static_cast<size_t>(length), handle));
        if ( count == 0 && std::feof(handle) ) {
            return -1;
        }
        return count;
    }

    void
    close() override
    {
        if ( handle != nullptr ) {
            std::fclose(handle);
            handle = nullptr;
        }
    }
};

// The standard input of a child process, or a stream that discards
class ProcessOutputStream : public OutputStream {
  private:
    FILE *handle;

  public:
    explicit ProcessOutputStream(int fd) : handle(fd >= 0 ? fdopen(fd, "w") : nullptr) {}

    ~ProcessOutputStream() override
    {
        close();
    }

    void
    write(int value) override
    {
        if ( handle != nullptr ) {
            std::fputc(value & 0xFF, handle);
        }
    }

    void
    write(const unsigned char *buffer, int offset, int length) override
    {
        if ( handle != nullptr && buffer != nullptr && offset >= 0 && length > 0 ) {
            std::fwrite(buffer + offset, 1, static_cast<size_t>(length), handle);
        }
    }

    void
    flush() override
    {
        if ( handle != nullptr ) {
            std::fflush(handle);
        }
    }

    void
    close() override
    {
        if ( handle != nullptr ) {
            std::fclose(handle);
            handle = nullptr;
        }
    }
};

// A child process of `/bin/sh -c`
class ShellProcess : public Process {
  private:
    pid_t pid;
    bool ended;
    int exitCode;
    ProcessInputStream input;
    ProcessOutputStream output;

  public:
    ShellProcess(pid_t inPid, int outputFd, int inputFd) :
        pid(inPid), ended(false), exitCode(-1), input(outputFd), output(inputFd)
    {
    }

    ~ShellProcess() override
    {
        waitFor();
    }

    InputStream *
    getInputStream() override
    {
        return &input;
    }

    OutputStream *
    getOutputStream() override
    {
        return &output;
    }

    int
    waitFor() override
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
            ended = true;
            if ( result == pid && WIFEXITED(status) ) {
                exitCode = WEXITSTATUS(status);
            }
            else if ( result == pid && WIFSIGNALED(status) ) {
                exitCode = 128 + WTERMSIG(status);
            }
        }
        return exitCode;
    }

    int
    exitValue() override
    {
        if ( !ended ) {
            int status = 0;
            pid_t result = waitpid(pid, &status, WNOHANG);
            if ( result == 0 ) {
                throw IllegalThreadStateException("process has not exited");
            }
            ended = true;
            if ( result == pid && WIFEXITED(status) ) {
                exitCode = WEXITSTATUS(status);
            }
            else if ( result == pid && WIFSIGNALED(status) ) {
                exitCode = 128 + WTERMSIG(status);
            }
        }
        return exitCode;
    }

    void
    destroy() override
    {
        if ( !ended ) {
            kill(pid, SIGTERM);
        }
    }
};

// The pipe ends are not inherited by the other processes started later
void
closeOnExec(int fds[2])
{
    if ( fds[0] >= 0 ) {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    }
    if ( fds[1] >= 0 ) {
        fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    }
}

void
closePipe(int fds[2])
{
    if ( fds[0] >= 0 ) {
        ::close(fds[0]);
    }
    if ( fds[1] >= 0 ) {
        ::close(fds[1]);
    }
}

}

ProcessBuilder::ProcessBuilder(const String &command) :
    commandLine(command), inputPipe(true), outputPipe(true)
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
    std::fflush(nullptr);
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
        execl("/bin/sh", "sh", "-c", commandLine.c_str(), static_cast<char *>(nullptr));
        _exit(127);
    }
    if ( inputPipe ) {
        ::close(toChild[0]);
    }
    if ( outputPipe ) {
        ::close(fromChild[1]);
    }
    return new ShellProcess(pid, outputPipe ? fromChild[0] : -1, inputPipe ? toChild[1] : -1);
}

}
