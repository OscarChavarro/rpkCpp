#ifndef __PIPE_INPUT_STREAM__
#define __PIPE_INPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"
#include "java/lang/Process.h"

class PipeInputStream : public InputStream {
  private:
    /// OWN: deleted in `close`, called by the destructor.
    Process *process;

    PipeInputStream(const PipeInputStream &);
    PipeInputStream &operator=(const PipeInputStream &);

  public:
    /// BORROW: `commandRef`: valid during the call; never deleted here.
    explicit PipeInputStream(const char *commandRef);
    ~PipeInputStream();

    BOOLEAN
    isOpen() const;

    int
    read();

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int
    read(unsigned char *bufferRef, int offset, int length);

    void
    close();

    void
    dispose();
};

#endif
