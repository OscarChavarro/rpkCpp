#ifndef __PERSISTENCE_ELEMENT__
#define __PERSISTENCE_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"

/**
Result of the checked operations of `PersistenceElement` and of the static
checked operations of `FilePersistenceElement` (the methods that return an
`int` status instead of logging the problem). They never throw.
*/
enum PersistenceStatus {
    PERSISTENCE_OK = 0,
    // the stream ended before the requested bytes
    PERSISTENCE_END_OF_STREAM,
    // the stream could not be opened or reported a read or write failure
    PERSISTENCE_IO_ERROR,
    // null buffer or value pointer, negative length, count or position
    PERSISTENCE_INVALID_ARGUMENT,
    // the stream can not position (or does not know its position or length)
    PERSISTENCE_NOT_SEEKABLE
};

/**
C++ port of `vsdk.toolkit.io.PersistenceElement`.

A positioned channel of typed data, bound to one source or destination of
bytes: a file, a stream, a memory buffer or a remote resource. Persistence
classes (readers and writers of file formats) use an instance of it to read
and write numbers and texts in their binary encodings, instead of working on
`InputStream`s and `OutputStream`s directly.

The methods name the width and the byte order of the data they read or
write. Every operation returns a `PersistenceStatus`: a read that finds the
end of the data before its last byte returns `PERSISTENCE_END_OF_STREAM`
(where Java throws `EOFException`).

C++ port note: the unsigned 16 bit and the 32 bit values are `long` here
(`int` in the cpp port), since `int` has 16 bits on Turbo C++. Turbo C++ 3.0
takes `long long` as a 32 bit `long`: there, without VSDK_HAS_LONG_LONG, the
64 bit operations keep only the low 32 bits of the value.

Labels are hints given by persistence classes about the meaning of the data
between a call to `startLabel` and its `endLabel`. Implementations that have
no use for them keep the default bodies, which ignore them, so persistence
classes can always give them.
*/
class PersistenceElement {
  public:
    virtual ~PersistenceElement();

    /// True when `seek`, `position` and `length` are available
    virtual BOOLEAN isSeekable() = 0;
    /// The offset, from the start of the data, of the next byte
    /// BORROW: `offsetRef`: valid during the call; never deleted here.
    virtual int position(long *offsetRef) = 0;
    /// Moves to an offset from the start of the data (as C's `fseek`)
    virtual int seek(long offset) = 0;
    /// Advances over the next bytes without interpreting them
    virtual int skip(long count) = 0;
    /// The size of the data in bytes, or -1 when it is not known
    /// BORROW: `sizeRef`: valid during the call; never deleted here.
    virtual int length(long *sizeRef) = 0;

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt8(int *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt8(int *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt16LE(int *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt16BE(int *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt16LE(long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt16BE(long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt32LE(long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt32BE(long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt32LE(unsigned long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readUInt32BE(unsigned long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt64LE(long long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readInt64BE(long long *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat32LE(float *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat32BE(float *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat64LE(double *valueRef) = 0;
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readFloat64BE(double *valueRef) = 0;
    /// A byte: FALSE when it is zero
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    virtual int readBoolean(BOOLEAN *valueRef) = 0;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int readBytes(unsigned char *bufferRef, int offset, int count) = 0;
    /**
    Reads exactly `size` bytes and gives them as text, up to the first null
    character (the padding of fixed size names).
    */
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readFixedSizeAsciiString(int size, String *textRef) = 0;
    /// A text ended by a null character
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readAsciiString(String *textRef) = 0;
    /// A UTF-8 text ended by a null character
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readUtf8String(String *textRef) = 0;
    /// The bytes up to the next '\n', without the '\r's
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readAsciiLine(String *textRef) = 0;
    /// The bytes (UTF-8) up to the next '\n', without the '\r's
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int readUtf8Line(String *textRef) = 0;
    /// The bytes up to the next of the separators, which is read and dropped
    /// BORROW: `separatorsRef`, `textRef`: valid during the call; never deleted here.
    virtual int readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, String *textRef) = 0;

    virtual int writeInt8(int value) = 0;
    virtual int writeInt16LE(int value) = 0;
    virtual int writeInt16BE(int value) = 0;
    virtual int writeInt32LE(long value) = 0;
    virtual int writeInt32BE(long value) = 0;
    virtual int writeInt64LE(long long value) = 0;
    virtual int writeInt64BE(long long value) = 0;
    virtual int writeFloat32LE(float value) = 0;
    virtual int writeFloat32BE(float value) = 0;
    virtual int writeFloat64LE(double value) = 0;
    virtual int writeFloat64BE(double value) = 0;
    virtual int writeBoolean(BOOLEAN value) = 0;
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    virtual int writeBytes(const unsigned char *bufferRef, int offset, int count) = 0;
    /// The bytes of the text and a null character
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeAsciiString(const char *textRef) = 0;
    /// The bytes (UTF-8) of the text and a null character
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeUtf8String(const char *textRef) = 0;
    /// The bytes of the text and a '\n'
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeAsciiLine(const char *textRef) = 0;
    /// The bytes (UTF-8) of the text and a '\n'
    /// BORROW: `textRef`: valid during the call; never deleted here.
    virtual int writeUtf8Line(const char *textRef) = 0;
    virtual int flush() = 0;

    /**
    Starts a label over the data read or written until its `endLabel`.
    @param typeNameRef the qualified name of the class of the entity the data
    describe, such as "vsdk.toolkit.common.linealAlgebra.Vector3D"
    @param nameRef the role of the data in that entity, such as "position"
    @return the label to give to `endLabel`, owned by the element;
    `&PersistenceLabel::NONE` when the implementation ignores labels
    */
    /// BORROW: `typeNameRef`, `nameRef`: valid during the call; never deleted here.
    /// BORROW (return): label owned by this element, or the shared `NONE`; valid until `endLabel`;
    /// never deleted by the caller.
    virtual PersistenceLabel *startLabel(const char *typeNameRef, const char *nameRef);
    /// Ends a label given by `startLabel`, and the ones started after it
    /// BORROW: `labelRef`: valid during the call; never deleted here.
    virtual void endLabel(PersistenceLabel *labelRef);

    virtual int close() = 0;
};

#endif
