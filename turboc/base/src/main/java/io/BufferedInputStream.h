#ifndef __BUFFERED_INPUT_STREAM__
#define __BUFFERED_INPUT_STREAM__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/InputStream.h"

class BufferedInputStream : public InputStream {
  protected:
    /// BORROW: stream of the caller; must outlive this one, which closes it but never deletes it;
    /// null once closed.
    InputStream *inputStreamRef;

  public:
    /// BORROW: `inputStreamRef`: stream of the caller; must outlive this one, which closes it but
    /// never deletes it.
    explicit BufferedInputStream(InputStream *inputStreamRef = NULL);
    ~BufferedInputStream();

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
