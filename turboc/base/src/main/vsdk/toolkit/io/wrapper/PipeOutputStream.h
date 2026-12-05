#ifndef __PIPE_OUTPUT_STREAM__
#define __PIPE_OUTPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/lang/Process.h"

class PipeOutputStream : public OutputStream {
  private:
    Process *process;

    PipeOutputStream(const PipeOutputStream &);
    PipeOutputStream &operator=(const PipeOutputStream &);

  public:
    explicit PipeOutputStream(const char *command);
    ~PipeOutputStream();

    BOOLEAN
    isOpen() const;

    void
    write(int value);

    void
    write(const unsigned char *buffer, int offset, int length);

    void
    flush();

    void
    close();

    void
    dispose();
};

#endif
