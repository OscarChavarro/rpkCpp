#ifndef __GZIP_PERSISTENCE_ELEMENT__
#define __GZIP_PERSISTENCE_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

/**
A `PersistenceElement` that reads the inflated bytes of a gzip stream (RFC
1952), given by another element. It decorates a source, so a reader of a
file format reads plain bytes whether the file was compressed or not (as
Java's `java.util.zip.GZIPInputStream` over an `InputStream`). Streams of
several gzip members give their bytes one after the other.

It only reads, and can not seek. A corrupt or truncated stream ends the
bytes where the problem is found (as the end of the data would), and
`getProblem` tells it: a reader should check it when it finds the end.

The inflation is zlib's `inflate`, so the class works only when VITRAL is
built with zlib (`WITH_ZLIB`, which defines `VITRAL_WITH_ZLIB`); without
it, `isAvailable` is false and `of` gives nullptr.
*/
class GzipPersistenceElement : public FilePersistenceElement {
  private:
    /// OWN: deleted in `GzipPersistenceElement::~GzipPersistenceElement`.
    InputStream *inflater;

    /// OWN: `inflater`: ownership passes to this element; deleted in the destructor.
    explicit GzipPersistenceElement(InputStream *inflater);
    GzipPersistenceElement(const GzipPersistenceElement &other);
    GzipPersistenceElement &operator=(const GzipPersistenceElement &other);

  public:
    ~GzipPersistenceElement();

    /**
    @return empty while the stream is sound; else why the bytes ended
    before the end of the gzip stream (corrupt or truncated data)
    */
    String getProblem() const;

    /// @return true when this build of VITRAL can inflate gzip streams
    static BOOLEAN isAvailable();

    /**
    @param sourceRef a seekable element, at the start of the data to check
    @return true when the next bytes are the gzip magic number (0x1f 0x8b);
    the position of the source does not change
    */
    /// BORROW: `sourceRef`: valid during the call; never deleted here.
    static BOOLEAN startsWithGzipMagic(PersistenceElement *sourceRef);

    /**
    @param compressed the element of the gzip stream, which the new element
    owns: closing the new element closes it, and deleting it deletes it
    @return an element reading the inflated bytes, to be deleted by the
    caller; nullptr (and `compressed` deleted) when this build has no zlib
    */
    /// OWN: `compressed`: ownership passes to the new element, which deletes it when closed;
    /// deleted here when there is no zlib.
    /// OWN (return): new object, or null when there is no zlib; the caller deletes it.
    static GzipPersistenceElement *of(PersistenceElement *compressed);
};

#endif
