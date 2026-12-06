#ifndef __FILE_PERSISTENCE_ELEMENT__
#define __FILE_PERSISTENCE_ELEMENT__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"


/**
The `PersistenceElement` of `java::InputStream`s, `java::OutputStream`s, local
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

    explicit FilePersistenceElement(java::InputStream *input);
    explicit FilePersistenceElement(java::OutputStream *output);
    ~FilePersistenceElement() override;

    /**
    @return the element of a local file, to be deleted by the caller, or
    nullptr when the file can not be opened
    */
    static FilePersistenceElement *open(const char *fileName, OpenMode mode);
    /**
    @return an element reading the bytes, to be deleted by the caller; the
    bytes are not copied, and must live as long as the element
    */
    static FilePersistenceElement *ofBytes(const unsigned char *data, int length);

    bool isSeekable() override;
    int position(long *offset) override;
    int seek(long offset) override;
    int skip(long count) override;
    int length(long *size) override;

    int readInt8(int *value) override;
    int readUInt8(int *value) override;
    int readInt16LE(int *value) override;
    int readInt16BE(int *value) override;
    int readUInt16LE(int *value) override;
    int readUInt16BE(int *value) override;
    int readInt32LE(int *value) override;
    int readInt32BE(int *value) override;
    int readUInt32LE(unsigned int *value) override;
    int readUInt32BE(unsigned int *value) override;
    int readInt64LE(long long *value) override;
    int readInt64BE(long long *value) override;
    int readFloat32LE(float *value) override;
    int readFloat32BE(float *value) override;
    int readFloat64LE(double *value) override;
    int readFloat64BE(double *value) override;
    int readBoolean(bool *value) override;
    int readBytes(unsigned char *buffer, int offset, int count) override;
    int readFixedSizeAsciiString(int size, java::String *text) override;
    int readAsciiString(java::String *text) override;
    int readUtf8String(java::String *text) override;
    int readAsciiLine(java::String *text) override;
    int readUtf8Line(java::String *text) override;
    int readAsciiToken(const unsigned char *separators, int separatorsLength, java::String *text) override;

    int writeInt8(int value) override;
    int writeInt16LE(int value) override;
    int writeInt16BE(int value) override;
    int writeInt32LE(int value) override;
    int writeInt32BE(int value) override;
    int writeInt64LE(long long value) override;
    int writeInt64BE(long long value) override;
    int writeFloat32LE(float value) override;
    int writeFloat32BE(float value) override;
    int writeFloat64LE(double value) override;
    int writeFloat64BE(double value) override;
    int writeBoolean(bool value) override;
    int writeBytes(const unsigned char *buffer, int offset, int count) override;
    int writeAsciiString(const char *text) override;
    int writeUtf8String(const char *text) override;
    int writeAsciiLine(const char *text) override;
    int writeUtf8Line(const char *text) override;
    int flush() override;
    int close() override;


    static int readByteInt(java::InputStream &is);
    static int readByteUnsignedInt(java::InputStream &is);
    static void writeByte(java::OutputStream &os, unsigned char value);
    static void writeBool(java::OutputStream &os, bool value);

    static void readBytes(java::InputStream &is, unsigned char *bytesBuffer, int length);

    static void writeBytes(java::OutputStream &os, const unsigned char *bytesBuffer, int length);

    static int byteArray2signedShortBE(const unsigned char *arr, int start);
    static void signedShort2byteArrayBE(unsigned char *arr, int start, int num);
    static void signedShort2byteArrayLE(unsigned char *arr, int start, int num);
    static int byteArray2signedShortLE(const unsigned char *arr, int start);

    static long byteArray2longBE(const unsigned char *arr, int start);
    static long byteArray2longLE(const unsigned char *arr, int start);

    static float byteArray2floatBE(const unsigned char *arr, int start);
    static void float2byteArrayBE(unsigned char *arr, int start, float num);
    static void float2byteArrayLE(unsigned char *arr, int start, float num);
    static float byteArray2floatLE(const unsigned char *arr, int start);

    static double byteArray2doubleLE(const unsigned char *arr, int start);
    static double byteArray2doubleBE(const unsigned char *arr, int start);

    static int readSignedShortLE(java::InputStream &is);
    static int readSignedShortBE(java::InputStream &is);
    static void writeSignedShortBE(java::OutputStream &os, int num);
    static void writeSignedShortLE(java::OutputStream &os, int num);

    static long readLongLE(java::InputStream &is);
    static void writeInt32LE(java::OutputStream &os, int num);
    static void writeInt64LE(java::OutputStream &os, long long num);
    static void writeDoubleLE(java::OutputStream &os, double num);

    static long readLongBE(java::InputStream &is);

    static float readFloatLE(java::InputStream &is);
    static double readDoubleLE(java::InputStream &is);
    static double readDoubleBE(java::InputStream &is);
    static float readFloatBE(java::InputStream &is);

    static void writeFloatBE(java::OutputStream &os, float num);
    static void writeFloatLE(java::OutputStream &os, float num);
    static void writeLongBE(java::OutputStream &os, long num);
    static void writeLongLE(java::OutputStream &os, long num);

    static char *readAsciiFixedSizeString(java::InputStream &is, int size);
    // Strings end with a null character and lines with '\n', without their
    // '\r's (the last line may lack its '\n', and at the end of the stream a
    // line is empty). They are returned as copies to free with free(); the
    // ones of the Utf8 methods have the UTF-8 encoding of the text.
    static char *readAsciiString(java::InputStream &is);
    static char *readUtf8String(java::InputStream &is);
    static char *readUtf8Line(java::InputStream &is);
    static char *readAsciiLine(java::InputStream &is);
    static char *readAsciiToken(java::InputStream &is, const unsigned char *separators, int separatorsLength);

    static void writeAsciiString(java::OutputStream &writer, const char *cad);
    static void writeUtf8String(java::OutputStream &writer, const char *cad);
    static void writeAsciiLine(java::OutputStream &writer, const char *cad);
    static void writeUtf8Line(java::OutputStream &writer, const char *cad);
    static bool verifyLibrary(const char *libname);

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter (untouched unless the result is
    // PERSISTENCE_OK). Unlike `readBytes`, a short read is reported, not
    // logged nor filled with zeros silently.

    static int readBytesChecked(java::InputStream &is, unsigned char *bytesBuffer, int length,
                                int *bytesRead = nullptr);
    static int writeBytesChecked(java::OutputStream &os, const unsigned char *bytesBuffer, int length);

    static int readInt8(java::InputStream &is, int *value);
    static int readUnsignedInt8(java::InputStream &is, int *value);
    static int readInt16LE(java::InputStream &is, int *value);
    static int readInt16BE(java::InputStream &is, int *value);
    static int readUnsignedInt16LE(java::InputStream &is, int *value);
    static int readUnsignedInt16BE(java::InputStream &is, int *value);
    static int readInt32LE(java::InputStream &is, int *value);
    static int readInt32BE(java::InputStream &is, int *value);
    static int readUnsignedInt32LE(java::InputStream &is, unsigned int *value);
    static int readUnsignedInt32BE(java::InputStream &is, unsigned int *value);

    // A text line without its end ('\n'); '\r' and NUL bytes are dropped, as
    // in `readAsciiLine`. PERSISTENCE_END_OF_STREAM when the stream ends
    // before the first byte, so an empty last line is told apart from the end.
    static int readAsciiLineChecked(java::InputStream &is, java::String *line);

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.
    static int flushChecked(java::OutputStream &os);
    static int closeChecked(java::OutputStream &os);

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.

    static int seek(java::InputStream &is, long position);
    static int tell(java::InputStream &is, long *position);
    static int skipBytes(java::InputStream &is, long count);
    static int length(java::InputStream &is, long *length);
    static int seekOutput(java::OutputStream &os, long position);
    static int tellOutput(java::OutputStream &os, long *position);

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    static int byteArray2signedByte(const unsigned char *arr, int start);
    static int byteArray2unsignedByte(const unsigned char *arr, int start);
    static int byteArray2unsignedShortLE(const unsigned char *arr, int start);
    static int byteArray2unsignedShortBE(const unsigned char *arr, int start);
    static int byteArray2signedIntLE(const unsigned char *arr, int start);
    static int byteArray2signedIntBE(const unsigned char *arr, int start);
    static unsigned int byteArray2unsignedIntLE(const unsigned char *arr, int start);
    static unsigned int byteArray2unsignedIntBE(const unsigned char *arr, int start);
    static void signedInt2byteArrayLE(unsigned char *arr, int start, int num);
    static void signedInt2byteArrayBE(unsigned char *arr, int start, int num);

    static void writeUnsignedShortLE(java::OutputStream &os, int num);
    static void writeUnsignedShortBE(java::OutputStream &os, int num);
    static void writeInt32BE(java::OutputStream &os, int num);
    static void writeUnsignedInt32LE(java::OutputStream &os, unsigned int num);
    static void writeUnsignedInt32BE(java::OutputStream &os, unsigned int num);
    static bool checkDirectory(const char *dirName);

  protected:
    static char *extractExtensionFromFile(const java::File &fd);

  private:
    java::InputStream *channelInput;
    java::OutputStream *channelOutput;
    bool ownsStreams;
    long channelPosition;
    unsigned char scalar[8];

    FilePersistenceElement(const FilePersistenceElement &other);
    FilePersistenceElement &operator=(const FilePersistenceElement &other);

    int readFully(unsigned char *buffer, int count);
    int readByteOrEnd();
    int writeFully(const unsigned char *buffer, int count);
    int writeText(const char *text, unsigned char terminator);
    int readDelimited(const unsigned char *separators, int separatorsLength, bool untilEnd, java::String *text);
    static void double2byteArrayLE(unsigned char *arr, int start, double num);
    static void reverseScalar(unsigned char *arr, int size);



    static void signedShort2byteArrayDirect(unsigned char *outArrayToBeExported, int inStartIndexInsideArray, int inNumberToConvert);

    static void signedShort2byteArrayInvert(unsigned char *outArrayToBeExported, int inStartIndexInsideArray, int inNumberToConvert);

    static int byteArray2signedShortDirect(const unsigned char *arr, int start);
    static int byteArray2signedShortInvert(const unsigned char *arr, int start);

    static long byteArray2longDirect(const unsigned char *arr, int start);
    static long byteArray2longInvert(const unsigned char *arr, int start);

    static void signedInt2byteArrayDirect(unsigned char *arr, int start, long num);
    static void signedInt2byteArrayInvert(unsigned char *arr, int start, long num);
    static int signedByte2unsignedInteger(unsigned char value);

    static float byteArray2floatDirect(const unsigned char *arr, int start);
    static double byteArray2doubleDirect(const unsigned char *arr, int start);
    static float byteArray2floatInvert(const unsigned char *arr, int start);
    static double byteArray2doubleInvert(const unsigned char *arr, int start);

    static bool isInSet(unsigned char key, const unsigned char *set, int setLength);
    static char *duplicateCString(const char *text);
    static char *joinCString3(const char *first, const char *second, const char *third);
    static bool containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname);
};


#endif
