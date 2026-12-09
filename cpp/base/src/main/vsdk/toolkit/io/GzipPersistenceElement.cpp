#include "vsdk/toolkit/io/GzipPersistenceElement.h"

#ifdef VITRAL_WITH_ZLIB
#include <zlib.h>

namespace {

/**
The inflated bytes of the gzip members of an element, as a stream. The
compressed bytes are read in blocks when the element knows its length, and
byte by byte otherwise.
*/
class _GzipInflaterInputStream : public java::InputStream {
  private:
    static const int BLOCK = 16384;

    PersistenceElement *compressed;
    z_stream stream;
    bool streamReady;
    bool ended;
    unsigned char input[BLOCK];
    unsigned char output[BLOCK];
    int outputStart;
    int outputEnd;
    java::String problem;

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
                count = static_cast<int>(left);
            }
            if ( count <= 0 || compressed->readBytes(input, 0, count) != PERSISTENCE_OK ) {
                return 0;
            }
            return count;
        }
        int count = 0;
        int value = 0;
        while ( count < BLOCK && compressed->readUInt8(&value) == PERSISTENCE_OK ) {
            input[count++] = static_cast<unsigned char>(value);
        }
        return count;
    }

    /// Inflates the next block into `output`; false at the end of the data
    bool fillOutput()
    {
        outputStart = 0;
        outputEnd = 0;
        while ( !ended && outputEnd == 0 ) {
            if ( stream.avail_in == 0 ) {
                int count = fillInput();
                if ( count == 0 ) {
                    // The end of the data inside a member
                    ended = true;
                    problem = "The gzip stream ends before its last block";
                    return false;
                }
                stream.next_in = input;
                stream.avail_in = static_cast<uInt>(count);
            }
            stream.next_out = output;
            stream.avail_out = BLOCK;
            int status = inflate(&stream, Z_NO_FLUSH);
            outputEnd = BLOCK - static_cast<int>(stream.avail_out);
            if ( status == Z_STREAM_END ) {
                // Another member may follow the 8 bytes of the trailer
                if ( stream.avail_in == 0 ) {
                    int count = fillInput();
                    stream.next_in = input;
                    stream.avail_in = static_cast<uInt>(count);
                }
                // Bytes after the last member that do not start another
                // one are ignored, as Java's GZIPInputStream does
                if ( stream.avail_in == 0 || stream.next_in[0] != 0x1f ) {
                    ended = true;
                }
                else {
                    inflateReset(&stream);
                }
            }
            else if ( status != Z_OK && status != Z_BUF_ERROR ) {
                ended = true;
                outputEnd = 0;
                problem = java::String("Corrupt gzip stream (") +
                    (stream.msg != nullptr ? stream.msg : "inflate failed") + ")";
                return false;
            }
        }
        return outputEnd > 0;
    }

  public:
    explicit _GzipInflaterInputStream(PersistenceElement *compressed) :
        compressed(compressed), streamReady(false), ended(false),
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

    const java::String &getProblem() const
    {
        return problem;
    }

    ~_GzipInflaterInputStream() override
    {
        dispose();
    }

    int read() override
    {
        unsigned char value = 0;
        return read(&value, 0, 1) == 1 ? value : -1;
    }

    int read(unsigned char *buffer, int offset, int length) override
    {
        if ( compressed == nullptr || length <= 0 ) {
            return compressed == nullptr ? -1 : 0;
        }
        if ( outputStart == outputEnd && !fillOutput() ) {
            return -1;
        }
        int count = outputEnd - outputStart;
        if ( count > length ) {
            count = length;
        }
        for ( int i = 0; i < count; i++ ) {
            buffer[offset + i] = output[outputStart + i];
        }
        outputStart += count;
        return count;
    }

    void close() override
    {
        dispose();
    }

    void dispose() override
    {
        if ( streamReady ) {
            inflateEnd(&stream);
            streamReady = false;
        }
        if ( compressed != nullptr ) {
            compressed->close();
            delete compressed;
            compressed = nullptr;
        }
        ended = true;
    }
};

}
#endif

GzipPersistenceElement::GzipPersistenceElement(java::InputStream *inflater) :
    FilePersistenceElement(inflater), inflater(inflater)
{
}

GzipPersistenceElement::~GzipPersistenceElement()
{
    // The base element closes the inflater but does not own it
    FilePersistenceElement::close();
    delete inflater;
}

java::String
GzipPersistenceElement::getProblem() const
{
#ifdef VITRAL_WITH_ZLIB
    return static_cast<_GzipInflaterInputStream *>(inflater)->getProblem();
#else
    return java::String();
#endif
}

bool
GzipPersistenceElement::isAvailable()
{
#ifdef VITRAL_WITH_ZLIB
    return true;
#else
    return false;
#endif
}

bool
GzipPersistenceElement::startsWithGzipMagic(PersistenceElement *source)
{
    long here = 0;
    if ( source == nullptr || source->position(&here) != PERSISTENCE_OK ) {
        return false;
    }
    int first = 0;
    int second = 0;
    bool magic = source->readUInt8(&first) == PERSISTENCE_OK &&
        source->readUInt8(&second) == PERSISTENCE_OK &&
        first == 0x1f && second == 0x8b;
    return source->seek(here) == PERSISTENCE_OK && magic;
}

GzipPersistenceElement *
GzipPersistenceElement::of(PersistenceElement *compressed)
{
    if ( compressed == nullptr ) {
        return nullptr;
    }
#ifdef VITRAL_WITH_ZLIB
    return new GzipPersistenceElement(new _GzipInflaterInputStream(compressed));
#else
    compressed->close();
    delete compressed;
    return nullptr;
#endif
}
