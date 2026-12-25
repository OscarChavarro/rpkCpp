#ifndef __BUFFERED_OUTPUT_STREAM__
#define __BUFFERED_OUTPUT_STREAM__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/OutputStream.h"

class BufferedOutputStream : public OutputStream {
  protected:
    /// BORROW: stream of the caller; must outlive this one, which closes it but never deletes it;
    /// null once closed.
    OutputStream *outputStreamRef;

  public:
    /// BORROW: `outputStreamRef`: stream of the caller; must outlive this one, which closes it but
    /// never deletes it.
    explicit BufferedOutputStream(OutputStream *outputStreamRef = NULL);
    ~BufferedOutputStream();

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
