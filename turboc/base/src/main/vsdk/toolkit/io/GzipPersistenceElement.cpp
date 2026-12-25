#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"

#ifdef VITRAL_WITH_ZLIB
#include <zlib.h>

/**
The inflated bytes of the gzip members of an element, as a stream. The
compressed bytes are read in blocks when the element knows its length, and
byte by byte otherwise.
*/
class _GzipInflaterInputStream : public InputStream {
  private:
    enum { BLOCK = 16384 };

    /// OWN: deleted in `dispose`, called by `close` and the destructor.
    PersistenceElement *compressed;
    z_stream stream;
    BOOLEAN streamReady;
    BOOLEAN ended;
    unsigned char input[BLOCK];
    unsigned char output[BLOCK];
    int outputStart;
    int outputEnd;
    String problem;

    _GzipInflaterInputStream(const _GzipInflaterInputStream &other);
    _GzipInflaterInputStream &operator=(const _GzipInflaterInputStream &other);

    /// @return the compressed bytes read into `input`, 0 at the end
    int fillInput()
    {
        long here = 0;
        long size = 0;
        if ( compressed->position(&here) == PERSISTENCE_OK &&
             compressed->length(&size) == PERSISTENCE_OK ) {
            long left = size - here;
            int count = BLOCK;
            if ( left < count ) {
                count = ((int)(left));
            }
            if ( count <= 0 || compressed->readBytes(input, 0, count) != PERSISTENCE_OK ) {
                return 0;
            }
            return count;
        }
        int count = 0;
        int value = 0;
        while ( count < BLOCK && compressed->readUInt8(&value) == PERSISTENCE_OK ) {
            input[count++] = ((unsigned char)(value));
        }
        return count;
    }

    /// Inflates the next block into `output`; false at the end of the data
    BOOLEAN fillOutput()
    {
        outputStart = 0;
        outputEnd = 0;
        while ( !ended && outputEnd == 0 ) {
            if ( stream.avail_in == 0 ) {
                int count = fillInput();
                if ( count == 0 ) {
                    // The end of the data inside a member
                    ended = TRUE;
                    problem = "The gzip stream ends before its last block";
                    return FALSE;
                }
                stream.next_in = input;
                stream.avail_in = ((uInt)(count));
            }
            stream.next_out = output;
            stream.avail_out = BLOCK;
            int status = inflate(&stream, Z_NO_FLUSH);
            outputEnd = BLOCK - ((int)(stream.avail_out));
            if ( status == Z_STREAM_END ) {
                // Another member may follow the 8 bytes of the trailer
                if ( stream.avail_in == 0 ) {
                    int count = fillInput();
                    stream.next_in = input;
                    stream.avail_in = ((uInt)(count));
                }
                // Bytes after the last member that do not start another
                // one are ignored, as Java's GZIPInputStream does
                if ( stream.avail_in == 0 || stream.next_in[0] != 0x1f ) {
                    ended = TRUE;
                }
                else {
                    inflateReset(&stream);
                }
            }
            else if ( status != Z_OK && status != Z_BUF_ERROR ) {
                ended = TRUE;
                outputEnd = 0;
                problem = String("Corrupt gzip stream (") +
                    (stream.msg != NULL ? stream.msg : "inflate failed") + ")";
                return FALSE;
            }
        }
        return outputEnd > 0;
    }

  public:
    /// OWN: `compressed`: ownership passes to this stream; deleted in `dispose`, called by `close`
    /// and the destructor.
    explicit _GzipInflaterInputStream(PersistenceElement *compressed) :
        compressed(compressed), streamReady(FALSE), ended(FALSE),
        outputStart(0), outputEnd(0)
    {
        stream.zalloc = Z_NULL;
        stream.zfree = Z_NULL;
        stream.opaque = Z_NULL;
        stream.next_in = Z_NULL;
        stream.avail_in = 0;
        // 16 + window bits: gzip framing only
        streamReady = inflateInit2(&stream, 16 + MAX_WBITS) == Z_OK;
        ended = !streamReady;
        if ( !streamReady ) {
            problem = "zlib can not start inflating";
        }
    }

    const String &getProblem() const
    {
        return problem;
    }

    ~_GzipInflaterInputStream()
    {
        dispose();
    }

    int read()
    {
        unsigned char value = 0;
        return read(&value, 0, 1) == 1 ? value : -1;
    }

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int read(unsigned char *bufferRef, int offset, int length)
    {
        if ( compressed == NULL || length <= 0 ) {
            return compressed == NULL ? -1 : 0;
        }
        if ( outputStart == outputEnd && !fillOutput() ) {
            return -1;
        }
        int count = outputEnd - outputStart;
        if ( count > length ) {
            count = length;
        }
        for ( int i = 0; i < count; i++ ) {
            bufferRef[offset + i] = output[outputStart + i];
        }
        outputStart += count;
        return count;
    }

    void close()
    {
        dispose();
    }

    void dispose()
    {
        if ( streamReady ) {
            inflateEnd(&stream);
            streamReady = FALSE;
        }
        if ( compressed != NULL ) {
            compressed->close();
            delete compressed;
            compressed = NULL;
        }
        ended = TRUE;
    }
};

#endif

GzipPersistenceElement::GzipPersistenceElement(InputStream *inflater) :
    FilePersistenceElement(inflater), inflater(inflater)
{
}

GzipPersistenceElement::~GzipPersistenceElement()
{
    // The base element closes the inflater but does not own it
    FilePersistenceElement::close();
    delete inflater;
}

String
GzipPersistenceElement::getProblem() const
{
#ifdef VITRAL_WITH_ZLIB
    return ((_GzipInflaterInputStream *)(inflater))->getProblem();
#else
    return String();
#endif
}

BOOLEAN
GzipPersistenceElement::isAvailable()
{
#ifdef VITRAL_WITH_ZLIB
    return TRUE;
#else
    return FALSE;
#endif
}

BOOLEAN
GzipPersistenceElement::startsWithGzipMagic(PersistenceElement *sourceRef)
{
    long here = 0;
    if ( sourceRef == NULL || sourceRef->position(&here) != PERSISTENCE_OK ) {
        return FALSE;
    }
    int first = 0;
    int second = 0;
    BOOLEAN magic = sourceRef->readUInt8(&first) == PERSISTENCE_OK &&
        sourceRef->readUInt8(&second) == PERSISTENCE_OK &&
        first == 0x1f && second == 0x8b;
    return sourceRef->seek(here) == PERSISTENCE_OK && magic;
}

GzipPersistenceElement *
GzipPersistenceElement::of(PersistenceElement *compressed)
{
    if ( compressed == NULL ) {
        return NULL;
    }
#ifdef VITRAL_WITH_ZLIB
    return new GzipPersistenceElement(new _GzipInflaterInputStream(compressed));
#else
    compressed->close();
    delete compressed;
    return NULL;
#endif
}
