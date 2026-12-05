#ifndef __PIPE_INPUT_STREAM__
#define __PIPE_INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/lang/Process.h"

class PipeInputStream : public InputStream {
  private:
    Process *process;

    PipeInputStream(const PipeInputStream &);
    PipeInputStream &operator=(const PipeInputStream &);

  public:
    explicit PipeInputStream(const char *command);
    ~PipeInputStream();

    BOOLEAN
    isOpen() const;

    int
    read();

    int
    read(unsigned char *buffer, int offset, int length);

    void
    close();

    void
    dispose();
};

#endif
