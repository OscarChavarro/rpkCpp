#ifndef __FILE_PERSISTENCE_ELEMENT__
#define __FILE_PERSISTENCE_ELEMENT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"


/**
The `PersistenceElement` of `InputStream`s, `OutputStream`s, local
files and memory buffers (C++ port of `vsdk.toolkit.io.FilePersistenceElement`).

An instance reads one input stream or writes one output stream. The streams
given to the constructors are not owned: the element closes them in `close`,
as in Java, but does not delete them. `open` and `ofBytes` create the stream,
which the element owns and deletes. The streams over a file and a
`ByteArrayInputStream` can seek; other streams can not, but they still count
the bytes that went through them.

The class also keeps, as static operations, the low level persistence
operations every persistence class used before `PersistenceElement` became
an interface: conversions between bit streams and the basic numeric data
types (composed with shifts, so they give the same result on little-endian
and big-endian hardware), texts over streams, and the checked operations,
which return a `PersistenceStatus`. Persistence classes that still use them
derive from this class and use its protected constructor.

The private "Direct" methods convert the bytes in little-endian order and
the "Invert" ones in big-endian order.
*/
class FilePersistenceElement : public PersistenceElement {
  protected:
    // For the persistence classes that derive from this class to use its
    // static operations: the instance can not read or write
    FilePersistenceElement();

  public:
    enum OpenMode {
        OPEN_READ,
        // the file is created, or truncated when it exists
        OPEN_WRITE
    };

    /// BORROW: `inputRef`: stream of the caller, must outlive this element, which closes it
    /// but never deletes it.
    explicit FilePersistenceElement(InputStream *inputRef);
    /// BORROW: `outputRef`: stream of the caller, must outlive this element, which closes it
    /// but never deletes it.
    explicit FilePersistenceElement(OutputStream *outputRef);
    ~FilePersistenceElement();

    /**
    @return the element of a local file, to be deleted by the caller, or
    NULL when the file can not be opened
    */
    /// BORROW: `fileNameRef`: valid during the call; never deleted here.
    /// OWN (return): new object, or null when the file can not be opened; the caller deletes it.
    static FilePersistenceElement *open(const char *fileNameRef, OpenMode mode);
    /**
    @return an element reading the bytes, to be deleted by the caller; the
    bytes are not copied, and must live as long as the element
    */
    /// BORROW: `dataRef`: bytes of the caller; must outlive the new element; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static FilePersistenceElement *ofBytes(const unsigned char *dataRef, int length);

    BOOLEAN isSeekable();
    /// BORROW: `offsetRef`: valid during the call; never deleted here.
    int position(long *offsetRef);
    int seek(long offset);
    int skip(long count);
    /// BORROW: `sizeRef`: valid during the call; never deleted here.
    int length(long *sizeRef);

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt8(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readUInt8(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt16LE(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt16BE(int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readUInt16LE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readUInt16BE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt32LE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt32BE(long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readUInt32LE(unsigned long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readUInt32BE(unsigned long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt64LE(long long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readInt64BE(long long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readFloat32LE(float *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readFloat32BE(float *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readFloat64LE(double *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readFloat64BE(double *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    int readBoolean(BOOLEAN *valueRef);
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int readBytes(unsigned char *bufferRef, int offset, int count);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readFixedSizeAsciiString(int size, String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readAsciiString(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readUtf8String(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readAsciiLine(String *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int readUtf8Line(String *textRef);
    /// BORROW: `separatorsRef`, `textRef`: valid during the call; never deleted here.
    int readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, String *textRef);

    int writeInt8(int value);
    int writeInt16LE(int value);
    int writeInt16BE(int value);
    int writeInt32LE(long value);
    int writeInt32BE(long value);
    int writeInt64LE(long long value);
    int writeInt64BE(long long value);
    int writeFloat32LE(float value);
    int writeFloat32BE(float value);
    int writeFloat64LE(double value);
    int writeFloat64BE(double value);
    int writeBoolean(BOOLEAN value);
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int writeBytes(const unsigned char *bufferRef, int offset, int count);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeAsciiString(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeUtf8String(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeAsciiLine(const char *textRef);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeUtf8Line(const char *textRef);
    int flush();
    int close();



    static int readByteInt(InputStream &is);
    static int readByteUnsignedInt(InputStream &is);
    static void writeByte(OutputStream &os, unsigned char value);
    static void writeBool(OutputStream &os, BOOLEAN value);

    /// BORROW: `bytesBufferRef`: valid during the call; never deleted here.
    static void readBytes(InputStream &is, unsigned char *bytesBufferRef, int length);

    /// BORROW: `bytesBufferRef`: valid during the call; never deleted here.
    static void writeBytes(OutputStream &os, const unsigned char *bytesBufferRef, int length);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2signedShortBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedShort2byteArrayBE(unsigned char *arrRef, int start, int num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedShort2byteArrayLE(unsigned char *arrRef, int start, int num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2signedShortLE(const unsigned char *arrRef, int start);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2longBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2longLE(const unsigned char *arrRef, int start);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static float byteArray2floatBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void float2byteArrayBE(unsigned char *arrRef, int start, float num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void float2byteArrayLE(unsigned char *arrRef, int start, float num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static float byteArray2floatLE(const unsigned char *arrRef, int start);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static double byteArray2doubleLE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static double byteArray2doubleBE(const unsigned char *arrRef, int start);

    static int readSignedShortLE(InputStream &is);
    static int readSignedShortBE(InputStream &is);
    static void writeSignedShortBE(OutputStream &os, int num);
    static void writeSignedShortLE(OutputStream &os, int num);

    static long readLongLE(InputStream &is);
    static void writeInt32LE(OutputStream &os, long num);
    static void writeInt64LE(OutputStream &os, long long num);
    static void writeDoubleLE(OutputStream &os, double num);

    static long readLongBE(InputStream &is);

    static float readFloatLE(InputStream &is);
    static double readDoubleLE(InputStream &is);
    static double readDoubleBE(InputStream &is);
    static float readFloatBE(InputStream &is);

    static void writeFloatBE(OutputStream &os, float num);
    static void writeFloatLE(OutputStream &os, float num);
    static void writeLongBE(OutputStream &os, long num);
    static void writeLongLE(OutputStream &os, long num);

    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readAsciiFixedSizeString(InputStream &is, int size);
    // Strings end with a null character and lines with '\n', without their
    // '\r's (the last line may lack its '\n', and at the end of the stream a
    // line is empty). They are returned as copies to free with free(); the
    // ones of the Utf8 methods have the UTF-8 encoding of the text.
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readAsciiString(InputStream &is);
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readUtf8String(InputStream &is);
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readUtf8Line(InputStream &is);
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readAsciiLine(InputStream &is);
    /// BORROW: `separatorsRef`: valid during the call; never deleted here.
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *readAsciiToken(InputStream &is, const unsigned char *separatorsRef, int separatorsLength);

    /// BORROW: `cadRef`: valid during the call; never deleted here.
    static void writeAsciiString(OutputStream &writer, const char *cadRef);
    /// BORROW: `cadRef`: valid during the call; never deleted here.
    static void writeUtf8String(OutputStream &writer, const char *cadRef);
    /// BORROW: `cadRef`: valid during the call; never deleted here.
    static void writeAsciiLine(OutputStream &writer, const char *cadRef);
    /// BORROW: `cadRef`: valid during the call; never deleted here.
    static void writeUtf8Line(OutputStream &writer, const char *cadRef);
    /// BORROW: `libnameRef`: valid during the call; never deleted here.
    static BOOLEAN verifyLibrary(const char *libnameRef);

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter (untouched unless the result is
    // PERSISTENCE_OK). Unlike `readBytes`, a short read is reported, not
    // logged nor filled with zeros silently.
    // C++ port note: the unsigned 16 bit and the 32 bit values are `long`
    // here (`int` in the cpp port), since `int` has 16 bits on Turbo C++.

    /// BORROW: `bytesBufferRef`, `bytesReadRef`: valid during the call; never deleted here.
    static int readBytesChecked(InputStream &is, unsigned char *bytesBufferRef, int length,
                                int *bytesReadRef = NULL);
    /// BORROW: `bytesBufferRef`: valid during the call; never deleted here.
    static int writeBytesChecked(OutputStream &os, const unsigned char *bytesBufferRef, int length);

    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readInt8(InputStream &is, int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readUnsignedInt8(InputStream &is, int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readInt16LE(InputStream &is, int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readInt16BE(InputStream &is, int *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readUnsignedInt16LE(InputStream &is, long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readUnsignedInt16BE(InputStream &is, long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readInt32LE(InputStream &is, long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readInt32BE(InputStream &is, long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readUnsignedInt32LE(InputStream &is, unsigned long *valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static int readUnsignedInt32BE(InputStream &is, unsigned long *valueRef);

    // A text line without its end ('\n'); '\r' and NUL bytes are dropped, as
    // in `readAsciiLine`. PERSISTENCE_END_OF_STREAM when the stream ends
    // before the first byte, so an empty last line is told apart from the end.
    /// BORROW: `lineRef`: valid during the call; never deleted here.
    static int readAsciiLineChecked(InputStream &is, String *lineRef);

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.
    static int flushChecked(OutputStream &os);
    static int closeChecked(OutputStream &os);

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.

    static int seek(InputStream &is, long position);
    /// BORROW: `positionRef`: valid during the call; never deleted here.
    static int tell(InputStream &is, long *positionRef);
    static int skipBytes(InputStream &is, long count);
    /// BORROW: `lengthRef`: valid during the call; never deleted here.
    static int length(InputStream &is, long *lengthRef);
    static int seekOutput(OutputStream &os, long position);
    /// BORROW: `positionRef`: valid during the call; never deleted here.
    static int tellOutput(OutputStream &os, long *positionRef);

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2signedByte(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2unsignedByte(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2unsignedShortLE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2unsignedShortBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2signedIntLE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2signedIntBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static unsigned long byteArray2unsignedIntLE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static unsigned long byteArray2unsignedIntBE(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedInt2byteArrayLE(unsigned char *arrRef, int start, long num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedInt2byteArrayBE(unsigned char *arrRef, int start, long num);

    static void writeUnsignedShortLE(OutputStream &os, long num);
    static void writeUnsignedShortBE(OutputStream &os, long num);
    static void writeInt32BE(OutputStream &os, long num);
    static void writeUnsignedInt32LE(OutputStream &os, unsigned long num);
    static void writeUnsignedInt32BE(OutputStream &os, unsigned long num);
    /// BORROW: `dirNameRef`: valid during the call; never deleted here.
    static BOOLEAN checkDirectory(const char *dirNameRef);

  protected:
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *extractExtensionFromFile(const File &fd);

  private:
    /// BORROW: stream read, `ownedInput` or the one of the caller, or null; closed in `close`,
    /// never deleted through this pointer.
    InputStream *channelInputRef;
    /// BORROW: stream written, `ownedOutput` or the one of the caller, or null; closed in `close`,
    /// never deleted through this pointer.
    OutputStream *channelOutputRef;
    /// OWN: stream made by `open` or `ofBytes`, else null; deleted in `close`.
    InputStream *ownedInput;
    /// OWN: stream made by `open`, else null; deleted in `close`.
    OutputStream *ownedOutput;
    long channelPosition;
    unsigned char scalar[8];

    FilePersistenceElement(const FilePersistenceElement &other);
    FilePersistenceElement &operator=(const FilePersistenceElement &other);

    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int readFully(unsigned char *bufferRef, int count);
    int readByteOrEnd();
    /// BORROW: `bufferRef`: valid during the call; never deleted here.
    int writeFully(const unsigned char *bufferRef, int count);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    int writeText(const char *textRef, unsigned char terminator);
    /// BORROW: `separatorsRef`, `textRef`: valid during the call; never deleted here.
    int readDelimited(const unsigned char *separatorsRef, int separatorsLength, BOOLEAN untilEnd, String *textRef);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void double2byteArrayLE(unsigned char *arrRef, int start, double num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void reverseScalar(unsigned char *arrRef, int size);


    /// BORROW: `outArrayToBeExportedRef`: valid during the call; never deleted here.
    static void signedShort2byteArrayDirect(unsigned char *outArrayToBeExportedRef, int inStartIndexInsideArray, int inNumberToConvert);

    /// BORROW: `outArrayToBeExportedRef`: valid during the call; never deleted here.
    static void signedShort2byteArrayInvert(unsigned char *outArrayToBeExportedRef, int inStartIndexInsideArray, int inNumberToConvert);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2signedShortDirect(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static int byteArray2signedShortInvert(const unsigned char *arrRef, int start);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2longDirect(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static long byteArray2longInvert(const unsigned char *arrRef, int start);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedInt2byteArrayDirect(unsigned char *arrRef, int start, long num);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static void signedInt2byteArrayInvert(unsigned char *arrRef, int start, long num);
    static int signedByte2unsignedInteger(unsigned char value);

    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static float byteArray2floatDirect(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static double byteArray2doubleDirect(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static float byteArray2floatInvert(const unsigned char *arrRef, int start);
    /// BORROW: `arrRef`: valid during the call; never deleted here.
    static double byteArray2doubleInvert(const unsigned char *arrRef, int start);

    /// BORROW: `setRef`: valid during the call; never deleted here.
    static BOOLEAN isInSet(unsigned char key, const unsigned char *setRef, int setLength);
    /// BORROW: `textRef`: valid during the call; never deleted here.
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *duplicateCString(const char *textRef);
    /// BORROW: `firstRef`, `secondRef`, `thirdRef`: valid during the call; never deleted here.
    /// OWN (return): new text made with `malloc`; the caller releases it with `free`.
    static char *joinCString3(const char *firstRef, const char *secondRef, const char *thirdRef);
    /// BORROW: `pathListRef`, `nativeLibnameRef`: valid during the call; never deleted here.
    static BOOLEAN containsExistingLibrary(const char *pathListRef, char pathSeparator, const char *nativeLibnameRef);
};

#endif
