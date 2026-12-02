#ifndef __PIPE_INPUT_STREAM__
#define __PIPE_INPUT_STREAM__


#include "java/io/InputStream.h"
#include "java/lang/Process.h"
class PipeInputStream : public java::InputStream {
  private:
    java::Process *process;

    PipeInputStream(const PipeInputStream &);
    PipeInputStream &operator=(const PipeInputStream &);

  public:
    explicit PipeInputStream(const char *command);
    ~PipeInputStream() override;

    bool
    isOpen() const;

    int
    read() override;

    int
    read(unsigned char *buffer, int offset, int length) override;

    void
    close() override;

    void
    dispose() override;
};

#endif
