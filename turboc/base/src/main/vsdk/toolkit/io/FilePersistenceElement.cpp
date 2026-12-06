#include <stdlib.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/StringBuilder.h"
#include "java/lang/System.h"
#include "java/nio/channels/FileChannel.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"


int
FilePersistenceElement::signedByte2unsignedInteger(unsigned char value) {
    return ((int)(value));
}

int
FilePersistenceElement::readByteInt(InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return ((int)(((signed char)(byteBuffer1byte[0]))));
}

int
FilePersistenceElement::readByteUnsignedInt(InputStream &is) {
    unsigned char byteBuffer1byte[1] = {0};
    readBytes(is, byteBuffer1byte, 1);
    return signedByte2unsignedInteger(byteBuffer1byte[0]);
}

void
FilePersistenceElement::writeByte(OutputStream &os, unsigned char value) {
    writeBytes(os, &value, 1);
}

void
FilePersistenceElement::writeBool(OutputStream &os, BOOLEAN value) {
    writeByte(os, ((unsigned char)(value ? 1 : 0)));
}

/**
Given a previously initialized array of bytes, this method fills it
with information readed from the given input stream.  If it is not
enough information to read (or a read fails), the rest of the array is
zero-filled and the error is logged.
@param is
@param bytesBuffer
*/
void
FilePersistenceElement::readBytes(InputStream &is, unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "invalid buffer");
        return;
    }
    int offset = 0;
    int numRead = 0;
    try {
        do {
            numRead = is.read(bytesBuffer, offset, (length - offset));
            if ( numRead <= 0 ) {
                break;
            }
            offset += numRead;
        } while ( offset < length && numRead >= 0 );
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "read error");
    }
#endif

    if ( offset < length ) {
        memset(bytesBuffer + offset, 0, ((size_t)(length - offset)));
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "could not read requested length");
    }
}

/**
Given a previously initialized array of bytes, this method writes it
to the given output stream.  A failed write is logged (use
`writeBytesChecked` to know about it).
@param os
@param bytesBuffer
*/
void
FilePersistenceElement::writeBytes(OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "invalid arguments");
        return;
    }
    if ( length == 0 ) {
        return;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "write error");
    }
#endif
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in direct endianess order.
@param outArrayToBeExported     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayDirect(
    unsigned char *outArrayToBeExported,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[i] = ((unsigned char)((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i)));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExported[i] = byteBuffer2byte[cnt];
    }
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in reverse endianess order.
@param outArrayToBeExported     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayInvert(
    unsigned char *outArrayToBeExported,
    int inStartIndexInsideArray,
    int inNumberToConvert)
{
    unsigned char byteBuffer2byte[2] = {0};
    int i;
    const int length = 2;

    for ( i = 0; i < length; i++ ) {
        byteBuffer2byte[length - i - 1] = ((unsigned char)((inNumberToConvert & (0xFF << 8 * i)) >> (8 * i)));
    }

    int cnt;
    for ( i = inStartIndexInsideArray, cnt = 0;
          i < (inStartIndexInsideArray + length);
          i++, cnt++ ) {
        outArrayToBeExported[i] = byteBuffer2byte[cnt];
    }
}

int
FilePersistenceElement::byteArray2signedShortDirect(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (high << 8 | low);
}

int
FilePersistenceElement::byteArray2signedShortInvert(const unsigned char *arr, int start) {
    const int low = arr[start] & 0xff;
    const int high = arr[start + 1] & 0xff;
    return (low << 8 | high);
}

long
FilePersistenceElement::byteArray2longDirect(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt = 0;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt++;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (((long)(tmp[i] & 0xff))) << shiftBy;
        i++;
    }
    return accum;
}

void
FilePersistenceElement::signedInt2byteArrayDirect(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[i] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

void
FilePersistenceElement::signedInt2byteArrayInvert(unsigned char *arr, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[len - i - 1] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arr[i] = tmp[cnt];
    }
}

long
FilePersistenceElement::byteArray2longInvert(const unsigned char *arr, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arr[i];
        cnt--;
    }

    long accum = 0;
    i = 0;
    for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
        accum |= (((long)(tmp[i] & 0xff))) << shiftBy;
        i++;
    }
    return accum;
}

// The bytes of a float or a double are in the memory of the host in the
// order of its integers, which may be any: they are reordered to little
// endian order (or back, the same reordering) without integers of their
// size, which Turbo C++ has not (its int has 16 bits and its long long 32).
static BOOLEAN
hostIsLittleEndian()
{
    const unsigned short probe = 1;
    return ((const unsigned char *)(&probe))[0] == 1 ? TRUE : FALSE;
}

static void
reorderHostBytes(const unsigned char *in, unsigned char *out, int length)
{
    int i;
    const BOOLEAN little = hostIsLittleEndian();
    for ( i = 0; i < length; i++ ) {
        if ( little ) {
            out[i] = in[i];
        }
        else {
            out[i] = in[length - 1 - i];
        }
    }
}

static void
reverseBytes(const unsigned char *in, unsigned char *out, int length)
{
    int i;
    for ( i = 0; i < length; i++ ) {
        out[i] = in[length - 1 - i];
    }
}

float
FilePersistenceElement::byteArray2floatDirect(const unsigned char *arr, int start) {
    unsigned char host[4];
    reorderHostBytes(arr + start, host, 4);
    float out = 0.0F;
    memcpy(&out, host, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleDirect(const unsigned char *arr, int start) {
    unsigned char host[8];
    reorderHostBytes(arr + start, host, 8);
    double out = 0.0;
    memcpy(&out, host, sizeof(double));
    return out;
}

float
FilePersistenceElement::byteArray2floatInvert(const unsigned char *arr, int start) {
    unsigned char littleEndian[4];
    reverseBytes(arr + start, littleEndian, 4);
    return byteArray2floatDirect(littleEndian, 0);
}

double
FilePersistenceElement::byteArray2doubleInvert(const unsigned char *arr, int start) {
    unsigned char littleEndian[8];
    reverseBytes(arr + start, littleEndian, 8);
    return byteArray2doubleDirect(littleEndian, 0);
}

int
FilePersistenceElement::byteArray2signedShortBE(const unsigned char *arr, int start) {
    return byteArray2signedShortInvert(arr, start);
}

void
FilePersistenceElement::signedShort2byteArrayBE(unsigned char *arr, int start, int num) {
    signedShort2byteArrayInvert(arr, start, num);
}

void
FilePersistenceElement::signedShort2byteArrayLE(unsigned char *arr, int start, int num) {
    signedShort2byteArrayDirect(arr, start, num);
}

int
FilePersistenceElement::byteArray2signedShortLE(const unsigned char *arr, int start) {
    return byteArray2signedShortDirect(arr, start);
}

long
FilePersistenceElement::byteArray2longBE(const unsigned char *arr, int start) {
    return byteArray2longInvert(arr, start);
}

long
FilePersistenceElement::byteArray2longLE(const unsigned char *arr, int start) {
    return byteArray2longDirect(arr, start);
}

float
FilePersistenceElement::byteArray2floatBE(const unsigned char *arr, int start) {
    return byteArray2floatInvert(arr, start);
}

void
FilePersistenceElement::float2byteArrayBE(unsigned char *arr, int start, float num) {
    unsigned char littleEndian[4];
    float2byteArrayLE(littleEndian, 0, num);
    reverseBytes(littleEndian, arr + start, 4);
}

void
FilePersistenceElement::float2byteArrayLE(unsigned char *arr, int start, float num) {
    unsigned char host[4];
    memcpy(host, &num, sizeof(float));
    reorderHostBytes(host, arr + start, 4);
}

float
FilePersistenceElement::byteArray2floatLE(const unsigned char *arr, int start) {
    return byteArray2floatDirect(arr, start);
}

double
FilePersistenceElement::byteArray2doubleLE(const unsigned char *arr, int start) {
    return byteArray2doubleDirect(arr, start);
}

double
FilePersistenceElement::byteArray2doubleBE(const unsigned char *arr, int start) {
    return byteArray2doubleInvert(arr, start);
}

int
FilePersistenceElement::readSignedShortLE(InputStream &is) {
    unsigned char byteBuffer2byte[2] = {0};
    readBytes(is, byteBuffer2byte, 2);
    return byteArray2signedShortLE(byteBuffer2byte, 0);
}

int
FilePersistenceElement::readSignedShortBE(InputStream &is) {
    unsigned char arr[2] = {0, 0};
    readBytes(is, arr, 2);
    return byteArray2signedShortBE(arr, 0);
}

void
FilePersistenceElement::writeSignedShortBE(OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayBE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

void
FilePersistenceElement::writeSignedShortLE(OutputStream &os, int num) {
    unsigned char byteBuffer2byte[2] = {0};
    signedShort2byteArrayLE(byteBuffer2byte, 0, num);
    writeBytes(os, byteBuffer2byte, 2);
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
FilePersistenceElement::readLongLE(InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longLE(bytesForLong, 0);
}

void
FilePersistenceElement::writeInt32LE(OutputStream &os, long num) {
    writeLongLE(os, num);
}

void
FilePersistenceElement::writeInt64LE(OutputStream &os, long long num) {
#ifdef VSDK_HAS_LONG_LONG
    const unsigned long long bits = ((unsigned long long)(num));
    writeInt32LE(os, ((long)(bits & VSDK_ULL(0xFFFFFFFF))));
    writeInt32LE(os, ((long)((bits >> 32) & VSDK_ULL(0xFFFFFFFF))));
#else
    // A long long of 32 bits: the high half is its sign
    writeInt32LE(os, ((long)(num)));
    if ( num < 0 ) {
        writeInt32LE(os, -1L);
    }
    else {
        writeInt32LE(os, 0L);
    }
#endif
}

void
FilePersistenceElement::writeDoubleLE(OutputStream &os, double num) {
    unsigned char host[8];
    unsigned char littleEndian[8];
    memcpy(host, &num, sizeof(double));
    reorderHostBytes(host, littleEndian, 8);
    writeBytes(os, littleEndian, 8);
}

/**
Pending to check. Is this really managing 64 bit long integers?
@param is
@return
*/
long
FilePersistenceElement::readLongBE(InputStream &is) {
    unsigned char bytesForLong[4] = {0};
    readBytes(is, bytesForLong, 4);
    return byteArray2longBE(bytesForLong, 0);
}

float
FilePersistenceElement::readFloatLE(InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatLE(byteBuffer4byte, 0);
}

double
FilePersistenceElement::readDoubleLE(InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleLE(byteBuffer8byte, 0);
}

double
FilePersistenceElement::readDoubleBE(InputStream &is) {
    unsigned char byteBuffer8byte[8] = {0};
    readBytes(is, byteBuffer8byte, 8);
    return byteArray2doubleBE(byteBuffer8byte, 0);
}

float
FilePersistenceElement::readFloatBE(InputStream &is) {
    unsigned char byteBuffer4byte[4] = {0};
    readBytes(is, byteBuffer4byte, 4);
    return byteArray2floatBE(byteBuffer4byte, 0);
}

void
FilePersistenceElement::writeFloatBE(OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayBE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeFloatLE(OutputStream &os, float num) {
    unsigned char byteBuffer4byte[4] = {0};
    float2byteArrayLE(byteBuffer4byte, 0, num);
    writeBytes(os, byteBuffer4byte, 4);
}

void
FilePersistenceElement::writeLongBE(OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayInvert(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

void
FilePersistenceElement::writeLongLE(OutputStream &os, long num) {
    unsigned char bytesForLong[4] = {0};
    signedInt2byteArrayDirect(bytesForLong, 0, num);
    writeBytes(os, bytesForLong, 4);
}

char *
FilePersistenceElement::readAsciiFixedSizeString(InputStream &is, int size) {
    if ( size <= 0 ) {
        return duplicateCString("");
    }

    char *msg = ((char *)(malloc(((size_t)(size)) + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiFixedSizeString", "allocation failure");
        return duplicateCString("");
    }
    readBytes(is, ((unsigned char *)(msg)), size);
    msg[size] = '\0';

    unsigned char skip[1] = {0};
    readBytes(is, skip, 1);

    return msg;
}

char *
FilePersistenceElement::readAsciiString(InputStream &is) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] != 0x00 ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( character[0] != 0x00 );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiString", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

char *
FilePersistenceElement::readUtf8String(InputStream &is) {
    // The bytes of the string are its UTF-8 encoding
    return readAsciiString(is);
}

char *
FilePersistenceElement::readUtf8Line(InputStream &is) {
    // The bytes of the line are its UTF-8 encoding
    return readAsciiLine(is);
}

char *
FilePersistenceElement::readAsciiLine(InputStream &is) {
    ArrayList<unsigned char> bytes(64);

    int character = is.read();
    while ( character >= 0 && character != '\n' ) {
        if ( character != '\r' && !bytes.add(((unsigned char)(character))) ) {
            Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
            return duplicateCString("");
        }
        character = is.read();
    }

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiLine", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

BOOLEAN
FilePersistenceElement::isInSet(unsigned char key, const unsigned char *set, int setLength) {
    for ( int i = 0; i < setLength; i++ ) {
        if ( key == set[i] ) {
            return TRUE;
        }
    }
    return FALSE;
}

char *
FilePersistenceElement::readAsciiToken(InputStream &is, const unsigned char *separators, int separatorsLength) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }
        if ( !isInSet(character[0], separators, separatorsLength) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( !isInSet(character[0], separators, separatorsLength) );

    const size_t length = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(length + 1)));
    if ( msg == NULL ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
        return duplicateCString("");
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[length] = '\0';
    return msg;
}

void
FilePersistenceElement::writeAsciiString(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8String(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeAsciiLine(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8Line(OutputStream &writer, const char *cad) {
    const char *text = cad == NULL ? "" : cad;
    const int textLength = ((int)(strlen(text)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(text)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

char *
FilePersistenceElement::duplicateCString(const char *text) {
    const char *source = text == NULL ? "" : text;
    const size_t length = strlen(source);
    char *copy = ((char *)(malloc(length + 1)));
    if ( copy == NULL ) {
        return NULL;
    }
    memcpy(copy, source, length + 1);
    return copy;
}


char *
FilePersistenceElement::joinCString3(const char *first, const char *second, const char *third) {
    const char *firstText = first == NULL ? "" : first;
    const char *secondText = second == NULL ? "" : second;
    const char *thirdText = third == NULL ? "" : third;

    const size_t firstLength = strlen(firstText);
    const size_t secondLength = strlen(secondText);
    const size_t thirdLength = strlen(thirdText);
    char *joined = ((char *)(malloc(firstLength + secondLength + thirdLength + 1)));
    if ( joined == NULL ) {
        return NULL;
    }

    memcpy(joined, firstText, firstLength);
    memcpy(joined + firstLength, secondText, secondLength);
    memcpy(joined + firstLength + secondLength, thirdText, thirdLength);
    joined[firstLength + secondLength + thirdLength] = '\0';
    return joined;
}




BOOLEAN
FilePersistenceElement::containsExistingLibrary(const char *pathList, char pathSeparator, const char *nativeLibname) {
    if ( pathList == NULL || nativeLibname == NULL || nativeLibname[0] == '\0' ) {
        return FALSE;
    }

    const char *tokenStart = pathList;
    while ( tokenStart != NULL ) {
        const char *cursor = tokenStart;
        while ( *cursor != '\0' && *cursor != pathSeparator ) {
            cursor++;
        }

        const size_t tokenLength = ((size_t)(cursor - tokenStart));
        if ( tokenLength > 0 ) {
            char *token = ((char *)(malloc(tokenLength + 1)));
            if ( token != NULL ) {
                memcpy(token, tokenStart, tokenLength);
                token[tokenLength] = '\0';

                char *fullPath = joinCString3(token, "/", nativeLibname);
                if ( fullPath != NULL ) {
                    File candidate(fullPath);
                    if ( candidate.exists() && candidate.canRead() && candidate.isFile() ) {
                        free(fullPath);
                        free(token);
                        return TRUE;
                    }
                    free(fullPath);
                }
                free(token);
            }
        }

        if ( *cursor == '\0' ) {
            break;
        }
        tokenStart = cursor + 1;
    }

    return FALSE;
}

BOOLEAN
FilePersistenceElement::verifyLibrary(const char *libname) {
    if ( libname == NULL || libname[0] == '\0' ) {
        return FALSE;
    }

    const char *prefix = "";
    const char *suffix = "";
    char separator = ':';
#if defined(_WIN32)
    suffix = ".dll";
    separator = ';';
#elif defined(__APPLE__)
    prefix = "lib";
    suffix = ".dylib";
#else
    prefix = "lib";
    suffix = ".so";
#endif

    char *nativeLibname = joinCString3(prefix, libname, suffix);
    if ( nativeLibname == NULL ) {
        return FALSE;
    }

    const char *paths = getenv("JAVA_LIBRARY_PATH");
    if ( paths == NULL || paths[0] == '\0' ) {
        paths = getenv("LD_LIBRARY_PATH");
    }

    BOOLEAN exists = FALSE;
    if ( paths != NULL && paths[0] != '\0' ) {
        exists = containsExistingLibrary(paths, separator, nativeLibname);
    }

#if !defined(_WIN32)
    if ( !exists ) {
        const char *fallbackUnixPaths[] = {
            "/lib", "/usr/lib", "/usr/local/lib", "/usr/X11R6/lib",
            "/usr/X11R6/lib64", "/usr/openwin/lib", "/usr/dt/lib",
            "/lib64", "/usr/lib64", "/usr/local/lib64"
        };
        for ( size_t i = 0; i < sizeof(fallbackUnixPaths) / sizeof(fallbackUnixPaths[0]); i++ ) {
            char *candidate = joinCString3(fallbackUnixPaths[i], "/", nativeLibname);
            if ( candidate != NULL ) {
                File file(candidate);
                if ( file.exists() && file.canRead() && file.isFile() ) {
                    exists = TRUE;
                    free(candidate);
                    break;
                }
                free(candidate);
            }
        }
    }
#endif

    free(nativeLibname);
    return exists;
}

BOOLEAN
FilePersistenceElement::checkDirectory(const char *dirName) {
    if ( dirName == NULL || dirName[0] == '\0' ) {
        System::err.print("Directory name is empty.\n");
        return FALSE;
    }

    File directory(dirName);
    if ( directory.exists() && !directory.isDirectory() ) {
        System::err.printf(
            "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
            dirName);
        return FALSE;
    }

    if ( !directory.exists() ) {
        if ( !directory.mkdirs() ) {
            System::err.printf(
                "Directory %s can not be created, check permisions and available free disk space.\n",
                dirName);
            return FALSE;
        }
    }

    if ( !directory.canRead() || !directory.canWrite() ) {
        System::err.printf(
            "Directory %s is not accessible for read/write operations.\n",
            dirName);
        return FALSE;
    }

    return TRUE;
}

/**
Given a filename, this method extract its extension and return it.
\todo : This method will fail when directory path or filename contains
more than one dot.  Needs to be fixed.
@param fd
@return file extension
*/
char *
FilePersistenceElement::extractExtensionFromFile(const File &fd) {
    String javaFilename = fd.getName();
    const char *raw = javaFilename.c_str();
    if ( raw == NULL || raw[0] == '\0' ) {
        javaFilename.dispose();
        return duplicateCString("");
    }

    const char *extension = raw;
    const char *cursor = raw;
    while ( TRUE ) {
        const char *dot = strchr(cursor, '.');
        if ( dot == NULL ) {
            break;
        }
        extension = dot + 1;
        cursor = dot + 1;
    }

    char *output = duplicateCString(extension);
    javaFilename.dispose();
    return output;
}

// Checked operations (see PersistenceStatus)

// Pointer to an `int` field of `ByteArrayInputStream`
typedef int ByteArrayInputStream::*_ByteArrayInputStreamField;

// Access to the protected fields of `ByteArrayInputStream` (the index
// of the next byte and the end of the data), which Java gives to subclasses.
class _ByteArrayInputStreamFields : public ByteArrayInputStream {
  public:
    static _ByteArrayInputStreamField position() { return &_ByteArrayInputStreamFields::pos; }
    static _ByteArrayInputStreamField end() { return &_ByteArrayInputStreamFields::count; }

  private:
    _ByteArrayInputStreamFields();
};

// The channel of a file stream, or NULL for other streams
static FileChannel *
channelOf(InputStream &is) {
    return is.instanceOf(FileInputStream::CLASS) ?
        ((FileInputStream *)(&is))->getChannel() : (FileChannel *)NULL;
}

static FileChannel *
channelOf(OutputStream &os) {
    return os.instanceOf(FileOutputStream::CLASS) ?
        ((FileOutputStream *)(&os))->getChannel() : (FileChannel *)NULL;
}

// False for a file stream whose file could not be opened
static BOOLEAN
isOpen(InputStream &is) {
    return !is.instanceOf(FileInputStream::CLASS) ||
        ((FileInputStream *)(&is))->getFD().valid();
}

static BOOLEAN
isOpen(OutputStream &os) {
    return !os.instanceOf(FileOutputStream::CLASS) ||
        ((FileOutputStream *)(&os))->getFD().valid();
}

static ByteArrayInputStream *
byteArrayOf(InputStream &is) {
    return is.instanceOf(ByteArrayInputStream::CLASS) ?
        (ByteArrayInputStream *)(&is) : (ByteArrayInputStream *)NULL;
}

int
FilePersistenceElement::readBytesChecked(InputStream &is, unsigned char *bytesBuffer, int length,
                                     int *bytesRead) {
    if ( bytesRead != NULL ) {
        *bytesRead = 0;
    }
    if ( bytesBuffer == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    int offset = 0;
    int status = PERSISTENCE_OK;
    try {
        while ( offset < length ) {
            const int n = is.read(bytesBuffer, offset, length - offset);
            if ( n <= 0 ) {
                break;
            }
            offset += n;
        }
        if ( offset < length ) {
            status = PERSISTENCE_END_OF_STREAM;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        status = PERSISTENCE_IO_ERROR;
    }
#endif
    if ( bytesRead != NULL ) {
        *bytesRead = offset;
    }
    return status;
}

int
FilePersistenceElement::readAsciiLineChecked(InputStream &is, String *line) {
    if ( line == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    StringBuilder text;
    unsigned char character[1] = {0};
    BOOLEAN anyByte = FALSE;
    while ( TRUE ) {
        const int status = readBytesChecked(is, character, 1);
        if ( status != PERSISTENCE_OK ) {
            if ( status == PERSISTENCE_END_OF_STREAM && anyByte ) {
                break;
            }
            return status;
        }
        anyByte = TRUE;
        if ( character[0] == '\n' ) {
            break;
        }
        if ( character[0] != '\r' && character[0] != 0x00 ) {
            text.append((char)(character[0]));
        }
    }
    *line = text.toString();
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::writeBytesChecked(OutputStream &os, const unsigned char *bytesBuffer, int length) {
    if ( bytesBuffer == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.write(bytesBuffer, 0, length);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::flushChecked(OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.flush();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::closeChecked(OutputStream &os) {
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.close();
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readInt8(InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt8(InputStream &is, int *value) {
    unsigned char arr[1] = {0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = ((int)(((short)(byteArray2unsignedShortLE(arr, 0)))));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(InputStream &is, int *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = ((int)(((short)(byteArray2unsignedShortBE(arr, 0)))));
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16LE(InputStream &is, long *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16BE(InputStream &is, long *value) {
    unsigned char arr[2] = {0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(InputStream &is, long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(InputStream &is, long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32LE(InputStream &is, unsigned long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32BE(InputStream &is, unsigned long *value) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntBE(arr, 0);
    }
    return status;
}

// Positioning

int
FilePersistenceElement::seek(InputStream &is, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            channel->position(position);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        if ( position > bytes->*_ByteArrayInputStreamFields::end() ) {
            return PERSISTENCE_IO_ERROR;
        }
        bytes->*_ByteArrayInputStreamFields::position() = ((int)(position));
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::tell(InputStream &is, long *position) {
    if ( position == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        *position = bytes->*_ByteArrayInputStreamFields::position();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::skipBytes(InputStream &is, long count) {
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    long here = 0;
    long total = 0;
    if ( tell(is, &here) == PERSISTENCE_OK && length(is, &total) == PERSISTENCE_OK ) {
        // A seekable stream: stop at the end of the data
        const long target = here + count > total ? total : here + count;
        const int status = seek(is, target);
        if ( status != PERSISTENCE_OK ) {
            return status;
        }
        return target < here + count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    long skipped = 0;
    try {
        while ( skipped < count ) {
            const long n = is.skip(count - skipped);
            if ( n <= 0 ) {
                break;
            }
            skipped += n;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(InputStream &is, long *length) {
    if ( length == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(is);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *length = channel->size();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    ByteArrayInputStream *bytes = byteArrayOf(is);
    if ( bytes != NULL ) {
        *length = bytes->*_ByteArrayInputStreamFields::end();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::seekOutput(OutputStream &os, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(os);
    if ( channel == NULL ) {
        return PERSISTENCE_NOT_SEEKABLE;
    }
    if ( !channel->isOpen() ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        channel->position(position);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::tellOutput(OutputStream &os, long *position) {
    if ( position == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    FileChannel *channel = channelOf(os);
    if ( channel != NULL ) {
        if ( !channel->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *position = channel->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    if ( os.instanceOf(ByteArrayOutputStream::CLASS) ) {
        *position = ((ByteArrayOutputStream *)(&os))->size();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

// Byte arrays

int
FilePersistenceElement::byteArray2signedByte(const unsigned char *arr, int start) {
    return ((int)(((signed char)(arr[start]))));
}

int
FilePersistenceElement::byteArray2unsignedByte(const unsigned char *arr, int start) {
    return ((int)(arr[start]));
}

long
FilePersistenceElement::byteArray2unsignedShortLE(const unsigned char *arr, int start) {
    return ((long)(arr[start])) | (((long)(arr[start + 1])) << 8);
}

long
FilePersistenceElement::byteArray2unsignedShortBE(const unsigned char *arr, int start) {
    return (((long)(arr[start])) << 8) | ((long)(arr[start + 1]));
}

unsigned long
FilePersistenceElement::byteArray2unsignedIntLE(const unsigned char *arr, int start) {
    return ((unsigned long)(arr[start]))
        | (((unsigned long)(arr[start + 1])) << 8)
        | (((unsigned long)(arr[start + 2])) << 16)
        | (((unsigned long)(arr[start + 3])) << 24);
}

unsigned long
FilePersistenceElement::byteArray2unsignedIntBE(const unsigned char *arr, int start) {
    return (((unsigned long)(arr[start])) << 24)
        | (((unsigned long)(arr[start + 1])) << 16)
        | (((unsigned long)(arr[start + 2])) << 8)
        | ((unsigned long)(arr[start + 3]));
}

// Two's complement conversion without implementation-defined casts
static long
unsignedToSignedInt(unsigned long bits) {
    if ( bits <= 0x7fffffffUL ) {
        return ((long)(bits));
    }
    return -((long)(0xffffffffUL - bits)) - 1;
}

long
FilePersistenceElement::byteArray2signedIntLE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntLE(arr, start));
}

long
FilePersistenceElement::byteArray2signedIntBE(const unsigned char *arr, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntBE(arr, start));
}

void
FilePersistenceElement::signedInt2byteArrayLE(unsigned char *arr, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arr[start] = ((unsigned char)(bits & 0xff));
    arr[start + 1] = ((unsigned char)((bits >> 8) & 0xff));
    arr[start + 2] = ((unsigned char)((bits >> 16) & 0xff));
    arr[start + 3] = ((unsigned char)((bits >> 24) & 0xff));
}

void
FilePersistenceElement::signedInt2byteArrayBE(unsigned char *arr, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arr[start] = ((unsigned char)((bits >> 24) & 0xff));
    arr[start + 1] = ((unsigned char)((bits >> 16) & 0xff));
    arr[start + 2] = ((unsigned char)((bits >> 8) & 0xff));
    arr[start + 3] = ((unsigned char)(bits & 0xff));
}

void
FilePersistenceElement::writeUnsignedShortLE(OutputStream &os, long num) {
    unsigned char arr[2];
    arr[0] = ((unsigned char)(num & 0xff));
    arr[1] = ((unsigned char)((num >> 8) & 0xff));
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeUnsignedShortBE(OutputStream &os, long num) {
    unsigned char arr[2];
    arr[0] = ((unsigned char)((num >> 8) & 0xff));
    arr[1] = ((unsigned char)(num & 0xff));
    writeBytes(os, arr, 2);
}

void
FilePersistenceElement::writeInt32BE(OutputStream &os, long num) {
    unsigned char arr[4];
    signedInt2byteArrayBE(arr, 0, num);
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32LE(OutputStream &os, unsigned long num) {
    unsigned char arr[4];
    arr[0] = ((unsigned char)(num & 0xff));
    arr[1] = ((unsigned char)((num >> 8) & 0xff));
    arr[2] = ((unsigned char)((num >> 16) & 0xff));
    arr[3] = ((unsigned char)((num >> 24) & 0xff));
    writeBytes(os, arr, 4);
}

void
FilePersistenceElement::writeUnsignedInt32BE(OutputStream &os, unsigned long num) {
    unsigned char arr[4];
    arr[0] = ((unsigned char)((num >> 24) & 0xff));
    arr[1] = ((unsigned char)((num >> 16) & 0xff));
    arr[2] = ((unsigned char)((num >> 8) & 0xff));
    arr[3] = ((unsigned char)(num & 0xff));
    writeBytes(os, arr, 4);
}

// Instance channel

FilePersistenceElement::FilePersistenceElement():
    channelInput(NULL), channelOutput(NULL), ownsStreams(FALSE), channelPosition(0)
{
}

FilePersistenceElement::FilePersistenceElement(InputStream *input):
    channelInput(input), channelOutput(NULL), ownsStreams(FALSE), channelPosition(0)
{
    long here = 0;
    if ( input != NULL && tell(*input, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::FilePersistenceElement(OutputStream *output):
    channelInput(NULL), channelOutput(output), ownsStreams(FALSE), channelPosition(0)
{
    long here = 0;
    if ( output != NULL && tellOutput(*output, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::~FilePersistenceElement()
{
    FilePersistenceElement::close();
}

FilePersistenceElement *
FilePersistenceElement::open(const char *fileName, OpenMode mode)
{
    if ( fileName == NULL ) {
        return NULL;
    }
    FilePersistenceElement *element = NULL;
    if ( mode == OPEN_WRITE ) {
        FileOutputStream *stream = new FileOutputStream(fileName);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return NULL;
        }
        element = new FilePersistenceElement(stream);
    }
    else {
        FileInputStream *stream = new FileInputStream(fileName);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return NULL;
        }
        element = new FilePersistenceElement(stream);
    }
    element->ownsStreams = TRUE;
    return element;
}

FilePersistenceElement *
FilePersistenceElement::ofBytes(const unsigned char *data, int length)
{
    FilePersistenceElement *element = new FilePersistenceElement(new ByteArrayInputStream(data, length));
    element->ownsStreams = TRUE;
    return element;
}

BOOLEAN
FilePersistenceElement::isSeekable()
{
    long here = 0;
    if ( channelInput != NULL ) {
        return length(*channelInput, &here) == PERSISTENCE_OK;
    }
    return channelOutput != NULL && channelOf(*channelOutput) != NULL;
}

int
FilePersistenceElement::position(long *offset)
{
    if ( offset == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *offset = channelPosition;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::seek(long offset)
{
    if ( offset < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    int status = PERSISTENCE_IO_ERROR;
    if ( channelInput != NULL ) {
        long total = 0;
        if ( length(*channelInput, &total) == PERSISTENCE_OK && offset > total ) {
            return PERSISTENCE_END_OF_STREAM;
        }
        status = seek(*channelInput, offset);
    }
    else if ( channelOutput != NULL ) {
        status = seekOutput(*channelOutput, offset);
    }
    if ( status == PERSISTENCE_OK ) {
        channelPosition = offset;
    }
    return status;
}

int
FilePersistenceElement::skip(long count)
{
    if ( count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( channelInput == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    long total = 0;
    if ( length(*channelInput, &total) == PERSISTENCE_OK ) {
        if ( channelPosition + count > total ) {
            seek(total);
            return PERSISTENCE_END_OF_STREAM;
        }
        return seek(channelPosition + count);
    }
    long skipped = 0;
    while ( skipped < count ) {
        long done = channelInput->skip(count - skipped);
        if ( done <= 0 ) {
            if ( channelInput->read() < 0 ) {
                break;
            }
            done = 1;
        }
        skipped += done;
    }
    channelPosition += skipped;
    return skipped < count ? PERSISTENCE_END_OF_STREAM : PERSISTENCE_OK;
}

int
FilePersistenceElement::length(long *size)
{
    if ( size == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *size = -1;
    if ( channelInput != NULL ) {
        if ( length(*channelInput, size) != PERSISTENCE_OK ) {
            *size = -1;
        }
        return PERSISTENCE_OK;
    }
    FileChannel *channel = channelOutput == NULL ? NULL : channelOf(*channelOutput);
    if ( channel != NULL && channel->isOpen() ) {
        try {
            *size = channel->size();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
    }
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readFully(unsigned char *buffer, int count)
{
    if ( channelInput == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    int done = 0;
    const int status = readBytesChecked(*channelInput, buffer, count, &done);
    channelPosition += done;
    return status;
}

int
FilePersistenceElement::readByteOrEnd()
{
    if ( channelInput == NULL ) {
        return -1;
    }
    const int value = channelInput->read();
    if ( value >= 0 ) {
        channelPosition++;
    }
    return value;
}

int
FilePersistenceElement::writeFully(const unsigned char *buffer, int count)
{
    if ( channelOutput == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = writeBytesChecked(*channelOutput, buffer, count);
    if ( status == PERSISTENCE_OK ) {
        channelPosition += count;
    }
    return status;
}

void
FilePersistenceElement::reverseScalar(unsigned char *arr, int size)
{
    int i;
    for ( i = 0; i < size / 2; i++ ) {
        const unsigned char swap = arr[i];
        arr[i] = arr[size - 1 - i];
        arr[size - 1 - i] = swap;
    }
}

void
FilePersistenceElement::double2byteArrayLE(unsigned char *arr, int start, double num)
{
    unsigned char host[8];
    memcpy(host, &num, sizeof(double));
    reorderHostBytes(host, arr + start, 8);
}

int
FilePersistenceElement::readInt8(int *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt8(int *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(int *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // Sign extended, as Java's (short) cast (int has 32 bits off DOS)
        *value = (int)(short)byteArray2signedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(int *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // Sign extended, as Java's (short) cast (int has 32 bits off DOS)
        *value = (int)(short)byteArray2signedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16LE(long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16BE(long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2signedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32LE(unsigned long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32BE(unsigned long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2unsignedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt64LE(long long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
#ifdef VSDK_HAS_LONG_LONG
        const unsigned long long low = byteArray2unsignedIntLE(scalar, 0);
        const unsigned long long high = byteArray2unsignedIntLE(scalar, 4);
        *value = ((long long)((high << 32) | low));
#else
        *value = ((long long)(byteArray2signedIntLE(scalar, 0)));
#endif
    }
    return status;
}

int
FilePersistenceElement::readInt64BE(long long *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
#ifdef VSDK_HAS_LONG_LONG
        const unsigned long long high = byteArray2unsignedIntBE(scalar, 0);
        const unsigned long long low = byteArray2unsignedIntBE(scalar, 4);
        *value = ((long long)((high << 32) | low));
#else
        *value = ((long long)(byteArray2signedIntBE(scalar, 4)));
#endif
    }
    return status;
}

int
FilePersistenceElement::readFloat32LE(float *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2floatLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat32BE(float *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2floatBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64LE(double *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2doubleLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64BE(double *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *value = byteArray2doubleBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readBoolean(BOOLEAN *value)
{
    if ( value == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *value = scalar[0] != 0;
    }
    return status;
}

int
FilePersistenceElement::readBytes(unsigned char *buffer, int offset, int count)
{
    if ( buffer == NULL || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return readFully(buffer + offset, count);
}

int
FilePersistenceElement::readFixedSizeAsciiString(int size, String *text)
{
    if ( text == NULL || size < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    char *bytes = ((char *)(malloc(((size_t)(size)) + 1)));
    if ( bytes == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = readFully(((unsigned char *)(bytes)), size);
    bytes[size] = '\0';
    if ( status == PERSISTENCE_OK ) {
        *text = bytes;
    }
    free(bytes);
    return status;
}

int
FilePersistenceElement::readDelimited(const unsigned char *separators, int separatorsLength, BOOLEAN untilEnd,
                                      String *text)
{
    if ( text == NULL || separators == NULL || separatorsLength < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    ArrayList<unsigned char> bytes(64);
    int value = readByteOrEnd();
    const BOOLEAN empty = value < 0;
    while ( value >= 0 && !isInSet(((unsigned char)(value)), separators, separatorsLength) ) {
        if ( value != '\r' || separators[0] != '\n' ) {
            if ( !bytes.add(((unsigned char)(value))) ) {
                return PERSISTENCE_IO_ERROR;
            }
        }
        value = readByteOrEnd();
    }
    if ( value < 0 && (!untilEnd || empty) ) {
        return PERSISTENCE_END_OF_STREAM;
    }
    const size_t count = ((size_t)(bytes.size()));
    char *msg = ((char *)(malloc(count + 1)));
    if ( msg == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[count] = '\0';
    *text = msg;
    free(msg);
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readAsciiString(String *text)
{
    const unsigned char terminator[1] = {0x00};
    return readDelimited(terminator, 1, FALSE, text);
}

int
FilePersistenceElement::readUtf8String(String *text)
{
    return readAsciiString(text);
}

int
FilePersistenceElement::readAsciiLine(String *text)
{
    const unsigned char terminator[1] = {'\n'};
    return readDelimited(terminator, 1, TRUE, text);
}

int
FilePersistenceElement::readUtf8Line(String *text)
{
    return readAsciiLine(text);
}

int
FilePersistenceElement::readAsciiToken(const unsigned char *separators, int separatorsLength, String *text)
{
    return readDelimited(separators, separatorsLength, TRUE, text);
}

int
FilePersistenceElement::writeInt8(int value)
{
    scalar[0] = ((unsigned char)(value & 0xff));
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeInt16LE(int value)
{
    signedShort2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt16BE(int value)
{
    signedShort2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 2);
}

int
FilePersistenceElement::writeInt32LE(long value)
{
    signedInt2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt32BE(long value)
{
    signedInt2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeInt64LE(long long value)
{
#ifdef VSDK_HAS_LONG_LONG
    const unsigned long long bits = ((unsigned long long)(value));
    signedInt2byteArrayLE(scalar, 0, ((long)(bits & VSDK_ULL(0xFFFFFFFF))));
    signedInt2byteArrayLE(scalar, 4, ((long)((bits >> 32) & VSDK_ULL(0xFFFFFFFF))));
#else
    signedInt2byteArrayLE(scalar, 0, ((long)(value)));
    signedInt2byteArrayLE(scalar, 4, value < 0 ? -1L : 0L);
#endif
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeInt64BE(long long value)
{
#ifdef VSDK_HAS_LONG_LONG
    const unsigned long long bits = ((unsigned long long)(value));
    signedInt2byteArrayBE(scalar, 0, ((long)((bits >> 32) & VSDK_ULL(0xFFFFFFFF))));
    signedInt2byteArrayBE(scalar, 4, ((long)(bits & VSDK_ULL(0xFFFFFFFF))));
#else
    signedInt2byteArrayBE(scalar, 0, value < 0 ? -1L : 0L);
    signedInt2byteArrayBE(scalar, 4, ((long)(value)));
#endif
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat32LE(float value)
{
    float2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat32BE(float value)
{
    float2byteArrayBE(scalar, 0, value);
    return writeFully(scalar, 4);
}

int
FilePersistenceElement::writeFloat64LE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeFloat64BE(double value)
{
    double2byteArrayLE(scalar, 0, value);
    reverseScalar(scalar, 8);
    return writeFully(scalar, 8);
}

int
FilePersistenceElement::writeBoolean(BOOLEAN value)
{
    scalar[0] = value ? 1 : 0;
    return writeFully(scalar, 1);
}

int
FilePersistenceElement::writeBytes(const unsigned char *buffer, int offset, int count)
{
    if ( buffer == NULL || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return writeFully(buffer + offset, count);
}

int
FilePersistenceElement::writeText(const char *text, unsigned char terminator)
{
    const int count = text == NULL ? 0 : ((int)(strlen(text)));
    int status = writeFully(((const unsigned char *)(text == NULL ? "" : text)), count);
    if ( status == PERSISTENCE_OK ) {
        scalar[0] = terminator;
        status = writeFully(scalar, 1);
    }
    return status;
}

int
FilePersistenceElement::writeAsciiString(const char *text)
{
    return writeText(text, 0x00);
}

int
FilePersistenceElement::writeUtf8String(const char *text)
{
    return writeText(text, 0x00);
}

int
FilePersistenceElement::writeAsciiLine(const char *text)
{
    return writeText(text, '\n');
}

int
FilePersistenceElement::writeUtf8Line(const char *text)
{
    return writeText(text, '\n');
}

int
FilePersistenceElement::flush()
{
    return channelOutput == NULL ? PERSISTENCE_OK : flushChecked(*channelOutput);
}

int
FilePersistenceElement::close()
{
    int status = PERSISTENCE_OK;
    if ( channelInput != NULL ) {
        channelInput->close();
        if ( ownsStreams ) {
            delete channelInput;
        }
    }
    if ( channelOutput != NULL ) {
        status = closeChecked(*channelOutput);
        if ( ownsStreams ) {
            delete channelOutput;
        }
    }
    channelInput = NULL;
    channelOutput = NULL;
    ownsStreams = FALSE;
    return status;
}
