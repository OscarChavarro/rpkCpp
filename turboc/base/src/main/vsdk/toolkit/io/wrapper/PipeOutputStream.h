#ifndef __PIPE_OUTPUT_STREAM__
#define __PIPE_OUTPUT_STREAM__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/OutputStream.h"
#include "java/lang/Process.h"

class PipeOutputStream : public OutputStream {
  private:
    /// OWN: deleted in `close`, called by the destructor.
    Process *process;

    PipeOutputStream(const PipeOutputStream &);
    PipeOutputStream &operator=(const PipeOutputStream &);

  public:
    /// BORROW: `commandRef`: valid during the call; never deleted here.
    explicit PipeOutputStream(const char *commandRef);
    ~PipeOutputStream();

    BOOLEAN
    isOpen() const;

    void
    write(int value);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    void
    write(const unsigned char *bufferRef, int offset, int length);

    void
    flush();

    void
    close();

    void
    dispose();
};

#endif
