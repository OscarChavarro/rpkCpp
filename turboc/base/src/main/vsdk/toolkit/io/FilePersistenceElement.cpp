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
@param bytesBufferRef
*/
void
FilePersistenceElement::readBytes(InputStream &is, unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == NULL || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "invalid buffer");
        return;
    }
    int offset = 0;
    int numRead = 0;
    try {
        do {
            numRead = is.read(bytesBufferRef, offset, (length - offset));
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
        memset(bytesBufferRef + offset, 0, ((size_t)(length - offset)));
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readBytes", "could not read requested length");
    }
}

/**
Given a previously initialized array of bytes, this method writes it
to the given output stream.  A failed write is logged (use
`writeBytesChecked` to know about it).
@param os
@param bytesBufferRef
*/
void
FilePersistenceElement::writeBytes(OutputStream &os, const unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == NULL || length < 0 ) {
        Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "writeBytes", "invalid arguments");
        return;
    }
    if ( length == 0 ) {
        return;
    }
    try {
        os.write(bytesBufferRef, 0, length);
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
@param outArrayToBeExportedRef     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayDirect(
    unsigned char *outArrayToBeExportedRef,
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
        outArrayToBeExportedRef[i] = byteBuffer2byte[cnt];
    }
}

/**
Receives an signed 16 bits integer (C++ short) and exports its data to a
signed 8 bit byte array in reverse endianess order.
@param outArrayToBeExportedRef     byte array to be exported
@param inStartIndexInsideArray  index inside byte array to export data from
@param inNumberToConvert        signed 16 bits integer

Pending to check: verify if inNumberToConvert parameter could be used
of short type.
*/
void
FilePersistenceElement::signedShort2byteArrayInvert(
    unsigned char *outArrayToBeExportedRef,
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
        outArrayToBeExportedRef[i] = byteBuffer2byte[cnt];
    }
}

int
FilePersistenceElement::byteArray2signedShortDirect(const unsigned char *arrRef, int start) {
    const int low = arrRef[start] & 0xff;
    const int high = arrRef[start + 1] & 0xff;
    return (high << 8 | low);
}

int
FilePersistenceElement::byteArray2signedShortInvert(const unsigned char *arrRef, int start) {
    const int low = arrRef[start] & 0xff;
    const int high = arrRef[start + 1] & 0xff;
    return (low << 8 | high);
}

long
FilePersistenceElement::byteArray2longDirect(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt = 0;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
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
FilePersistenceElement::signedInt2byteArrayDirect(unsigned char *arrRef, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[i] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arrRef[i] = tmp[cnt];
    }
}

void
FilePersistenceElement::signedInt2byteArrayInvert(unsigned char *arrRef, int start, long num) {
    int i;
    const int len = 4;
    unsigned char tmp[len];

    for ( i = 0; i < len; i++ ) {
        tmp[len - i - 1] = ((unsigned char)((num & (0xFFL << (8 * i))) >> (8 * i)));
    }

    int cnt;
    for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
        arrRef[i] = tmp[cnt];
    }
}

long
FilePersistenceElement::byteArray2longInvert(const unsigned char *arrRef, int start) {
    int i;
    const int len = 4;
    int cnt = 3;
    unsigned char tmp[len];

    for ( i = start; i < (start + len); i++ ) {
        tmp[cnt] = arrRef[i];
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

/// BORROW: `inRef`, `outRef`: valid during the call; never deleted here.
static void
reorderHostBytes(const unsigned char *inRef, unsigned char *outRef, int length)
{
    int i;
    const BOOLEAN little = hostIsLittleEndian();
    for ( i = 0; i < length; i++ ) {
        if ( little ) {
            outRef[i] = inRef[i];
        }
        else {
            outRef[i] = inRef[length - 1 - i];
        }
    }
}

/// BORROW: `inRef`, `outRef`: valid during the call; never deleted here.
static void
reverseBytes(const unsigned char *inRef, unsigned char *outRef, int length)
{
    int i;
    for ( i = 0; i < length; i++ ) {
        outRef[i] = inRef[length - 1 - i];
    }
}

float
FilePersistenceElement::byteArray2floatDirect(const unsigned char *arrRef, int start) {
    unsigned char host[4];
    reorderHostBytes(arrRef + start, host, 4);
    float out = 0.0F;
    memcpy(&out, host, sizeof(float));
    return out;
}

double
FilePersistenceElement::byteArray2doubleDirect(const unsigned char *arrRef, int start) {
    unsigned char host[8];
    reorderHostBytes(arrRef + start, host, 8);
    double out = 0.0;
    memcpy(&out, host, sizeof(double));
    return out;
}

float
FilePersistenceElement::byteArray2floatInvert(const unsigned char *arrRef, int start) {
    unsigned char littleEndian[4];
    reverseBytes(arrRef + start, littleEndian, 4);
    return byteArray2floatDirect(littleEndian, 0);
}

double
FilePersistenceElement::byteArray2doubleInvert(const unsigned char *arrRef, int start) {
    unsigned char littleEndian[8];
    reverseBytes(arrRef + start, littleEndian, 8);
    return byteArray2doubleDirect(littleEndian, 0);
}

int
FilePersistenceElement::byteArray2signedShortBE(const unsigned char *arrRef, int start) {
    return byteArray2signedShortInvert(arrRef, start);
}

void
FilePersistenceElement::signedShort2byteArrayBE(unsigned char *arrRef, int start, int num) {
    signedShort2byteArrayInvert(arrRef, start, num);
}

void
FilePersistenceElement::signedShort2byteArrayLE(unsigned char *arrRef, int start, int num) {
    signedShort2byteArrayDirect(arrRef, start, num);
}

int
FilePersistenceElement::byteArray2signedShortLE(const unsigned char *arrRef, int start) {
    return byteArray2signedShortDirect(arrRef, start);
}

long
FilePersistenceElement::byteArray2longBE(const unsigned char *arrRef, int start) {
    return byteArray2longInvert(arrRef, start);
}

long
FilePersistenceElement::byteArray2longLE(const unsigned char *arrRef, int start) {
    return byteArray2longDirect(arrRef, start);
}

float
FilePersistenceElement::byteArray2floatBE(const unsigned char *arrRef, int start) {
    return byteArray2floatInvert(arrRef, start);
}

void
FilePersistenceElement::float2byteArrayBE(unsigned char *arrRef, int start, float num) {
    unsigned char littleEndian[4];
    float2byteArrayLE(littleEndian, 0, num);
    reverseBytes(littleEndian, arrRef + start, 4);
}

void
FilePersistenceElement::float2byteArrayLE(unsigned char *arrRef, int start, float num) {
    unsigned char host[4];
    memcpy(host, &num, sizeof(float));
    reorderHostBytes(host, arrRef + start, 4);
}

float
FilePersistenceElement::byteArray2floatLE(const unsigned char *arrRef, int start) {
    return byteArray2floatDirect(arrRef, start);
}

double
FilePersistenceElement::byteArray2doubleLE(const unsigned char *arrRef, int start) {
    return byteArray2doubleDirect(arrRef, start);
}

double
FilePersistenceElement::byteArray2doubleBE(const unsigned char *arrRef, int start) {
    return byteArray2doubleInvert(arrRef, start);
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

    /// OWN: returned to the caller.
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
    /// OWN: returned to the caller.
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
    /// OWN: returned to the caller.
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
FilePersistenceElement::isInSet(unsigned char key, const unsigned char *setRef, int setLength) {
    for ( int i = 0; i < setLength; i++ ) {
        if ( key == setRef[i] ) {
            return TRUE;
        }
    }
    return FALSE;
}

char *
FilePersistenceElement::readAsciiToken(InputStream &is, const unsigned char *separatorsRef, int separatorsLength) {
    unsigned char character[1] = {0};
    ArrayList<unsigned char> bytes(64);

    do {
        readBytes(is, character, 1);
        if ( character[0] == 0x00 ) {
            break;
        }
        if ( !isInSet(character[0], separatorsRef, separatorsLength) ) {
            if ( !bytes.add(character[0]) ) {
                Logger::reportMessage("FilePersistenceElement", Logger::ERROR, "readAsciiToken", "allocation failure");
                return duplicateCString("");
            }
        }
    } while ( !isInSet(character[0], separatorsRef, separatorsLength) );

    const size_t length = ((size_t)(bytes.size()));
    /// OWN: returned to the caller.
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
FilePersistenceElement::writeAsciiString(OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == NULL ? "" : cadRef;
    const int textLength = ((int)(strlen(textRef)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(textRef)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8String(OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == NULL ? "" : cadRef;
    const int textLength = ((int)(strlen(textRef)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(textRef)), textLength);
    }
    unsigned char end[1] = {'\0'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeAsciiLine(OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == NULL ? "" : cadRef;
    const int textLength = ((int)(strlen(textRef)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(textRef)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

void
FilePersistenceElement::writeUtf8Line(OutputStream &writer, const char *cadRef) {
    /// BORROW: parameter `cadRef`, string constant; valid in this function; never deleted here.
    const char *textRef = cadRef == NULL ? "" : cadRef;
    const int textLength = ((int)(strlen(textRef)));
    if ( textLength > 0 ) {
        writeBytes(writer, ((const unsigned char *)(textRef)), textLength);
    }
    unsigned char end[1] = {'\n'};
    writeBytes(writer, end, 1);
}

char *
FilePersistenceElement::duplicateCString(const char *textRef) {
    /// BORROW: parameter `textRef`, string constant; valid in this function; never deleted here.
    const char *sourceRef = textRef == NULL ? "" : textRef;
    const size_t length = strlen(sourceRef);
    /// OWN: returned to the caller.
    char *copy = ((char *)(malloc(length + 1)));
    if ( copy == NULL ) {
        return NULL;
    }
    memcpy(copy, sourceRef, length + 1);
    return copy;
}


char *
FilePersistenceElement::joinCString3(const char *firstRef, const char *secondRef, const char *thirdRef) {
    /// BORROW: parameter `firstRef`, string constant; valid in this function; never deleted here.
    const char *firstTextRef = firstRef == NULL ? "" : firstRef;
    /// BORROW: parameter `secondRef`, string constant; valid in this function; never deleted here.
    const char *secondTextRef = secondRef == NULL ? "" : secondRef;
    /// BORROW: parameter `thirdRef`, string constant; valid in this function; never deleted here.
    const char *thirdTextRef = thirdRef == NULL ? "" : thirdRef;

    const size_t firstLength = strlen(firstTextRef);
    const size_t secondLength = strlen(secondTextRef);
    const size_t thirdLength = strlen(thirdTextRef);
    /// OWN: returned to the caller.
    char *joined = ((char *)(malloc(firstLength + secondLength + thirdLength + 1)));
    if ( joined == NULL ) {
        return NULL;
    }

    memcpy(joined, firstTextRef, firstLength);
    memcpy(joined + firstLength, secondTextRef, secondLength);
    memcpy(joined + firstLength + secondLength, thirdTextRef, thirdLength);
    joined[firstLength + secondLength + thirdLength] = '\0';
    return joined;
}




BOOLEAN
FilePersistenceElement::containsExistingLibrary(const char *pathListRef, char pathSeparator, const char *nativeLibnameRef) {
    if ( pathListRef == NULL || nativeLibnameRef == NULL || nativeLibnameRef[0] == '\0' ) {
        return FALSE;
    }

    /// BORROW: `cursorRef`, parameter `pathListRef`; valid in this function; never deleted here.
    const char *tokenStartRef = pathListRef;
    while ( tokenStartRef != NULL ) {
        /// BORROW: `tokenStartRef`; valid in this function; never deleted here.
        const char *cursorRef = tokenStartRef;
        while ( *cursorRef != '\0' && *cursorRef != pathSeparator ) {
            cursorRef++;
        }

        const size_t tokenLength = ((size_t)(cursorRef - tokenStartRef));
        if ( tokenLength > 0 ) {
            /// OWN: deleted in this function.
            char *token = ((char *)(malloc(tokenLength + 1)));
            if ( token != NULL ) {
                memcpy(token, tokenStartRef, tokenLength);
                token[tokenLength] = '\0';

                /// OWN: deleted in this function.
                char *fullPath = joinCString3(token, "/", nativeLibnameRef);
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

        if ( *cursorRef == '\0' ) {
            break;
        }
        tokenStartRef = cursorRef + 1;
    }

    return FALSE;
}

BOOLEAN
FilePersistenceElement::verifyLibrary(const char *libnameRef) {
    if ( libnameRef == NULL || libnameRef[0] == '\0' ) {
        return FALSE;
    }

    /// BORROW: string constant; valid in this function; never deleted here.
    const char *prefixRef = "";
    /// BORROW: string constant; valid in this function; never deleted here.
    const char *suffixRef = "";
    char separator = ':';
#if defined(_WIN32)
    suffixRef = ".dll";
    separator = ';';
#elif defined(__APPLE__)
    prefixRef = "lib";
    suffixRef = ".dylib";
#else
    prefixRef = "lib";
    suffixRef = ".so";
#endif

    /// OWN: deleted in this function.
    char *nativeLibname = joinCString3(prefixRef, libnameRef, suffixRef);
    if ( nativeLibname == NULL ) {
        return FALSE;
    }

    /// BORROW: result of `getenv`; valid in this function; never deleted here.
    const char *pathsRef = getenv("JAVA_LIBRARY_PATH");
    if ( pathsRef == NULL || pathsRef[0] == '\0' ) {
        pathsRef = getenv("LD_LIBRARY_PATH");
    }

    BOOLEAN exists = FALSE;
    if ( pathsRef != NULL && pathsRef[0] != '\0' ) {
        exists = containsExistingLibrary(pathsRef, separator, nativeLibname);
    }

#if !defined(_WIN32)
    if ( !exists ) {
        /// BORROW: string constants; never deleted.
        const char *fallbackUnixPathsRef[] = {
            "/lib", "/usr/lib", "/usr/local/lib", "/usr/X11R6/lib",
            "/usr/X11R6/lib64", "/usr/openwin/lib", "/usr/dt/lib",
            "/lib64", "/usr/lib64", "/usr/local/lib64"
        };
        for ( size_t i = 0; i < sizeof(fallbackUnixPathsRef) / sizeof(fallbackUnixPathsRef[0]); i++ ) {
            /// OWN: deleted in this function.
            char *candidate = joinCString3(fallbackUnixPathsRef[i], "/", nativeLibname);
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
FilePersistenceElement::checkDirectory(const char *dirNameRef) {
    if ( dirNameRef == NULL || dirNameRef[0] == '\0' ) {
        System::err.print("Directory name is empty.\n");
        return FALSE;
    }

    File directory(dirNameRef);
    if ( directory.exists() && !directory.isDirectory() ) {
        System::err.printf(
            "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
            dirNameRef);
        return FALSE;
    }

    if ( !directory.exists() ) {
        if ( !directory.mkdirs() ) {
            System::err.printf(
                "Directory %s can not be created, check permisions and available free disk space.\n",
                dirNameRef);
            return FALSE;
        }
    }

    if ( !directory.canRead() || !directory.canWrite() ) {
        System::err.printf(
            "Directory %s is not accessible for read/write operations.\n",
            dirNameRef);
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
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *rawRef = javaFilename.c_str();
    if ( rawRef == NULL || rawRef[0] == '\0' ) {
        javaFilename.dispose();
        return duplicateCString("");
    }

    /// BORROW: `rawRef`, `dotRef`; valid in this function; never deleted here.
    const char *extensionRef = rawRef;
    /// BORROW: `rawRef`, `dotRef`; valid in this function; never deleted here.
    const char *cursorRef = rawRef;
    while ( TRUE ) {
        /// BORROW: result of `strchr`; valid in this function; never deleted here.
        const char *dotRef = strchr(cursorRef, '.');
        if ( dotRef == NULL ) {
            break;
        }
        extensionRef = dotRef + 1;
        cursorRef = dotRef + 1;
    }

    /// OWN: returned to the caller.
    char *output = duplicateCString(extensionRef);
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
/// BORROW (return): channel of the file stream, or null for other streams; valid while the stream
/// lives; never deleted.
static FileChannel *
channelOf(InputStream &is) {
    return is.instanceOf(FileInputStream::CLASS) ?
        ((FileInputStream *)(&is))->getChannel() : (FileChannel *)NULL;
}

/// BORROW (return): channel of the file stream, or null for other streams; valid while the stream
/// lives; never deleted.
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

/// BORROW (return): address of `is`; never deleted by the caller.
static ByteArrayInputStream *
byteArrayOf(InputStream &is) {
    return is.instanceOf(ByteArrayInputStream::CLASS) ?
        (ByteArrayInputStream *)(&is) : (ByteArrayInputStream *)NULL;
}

int
FilePersistenceElement::readBytesChecked(InputStream &is, unsigned char *bytesBufferRef, int length,
                                     int *bytesReadRef) {
    if ( bytesReadRef != NULL ) {
        *bytesReadRef = 0;
    }
    if ( bytesBufferRef == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(is) ) {
        return PERSISTENCE_IO_ERROR;
    }
    int offset = 0;
    int status = PERSISTENCE_OK;
    try {
        while ( offset < length ) {
            const int n = is.read(bytesBufferRef, offset, length - offset);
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
    if ( bytesReadRef != NULL ) {
        *bytesReadRef = offset;
    }
    return status;
}

int
FilePersistenceElement::readAsciiLineChecked(InputStream &is, String *lineRef) {
    if ( lineRef == NULL ) {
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
    *lineRef = text.toString();
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::writeBytesChecked(OutputStream &os, const unsigned char *bytesBufferRef, int length) {
    if ( bytesBufferRef == NULL || length < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    if ( !isOpen(os) ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        os.write(bytesBufferRef, 0, length);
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
FilePersistenceElement::readInt8(InputStream &is, int *valueRef) {
    unsigned char arr[1] = {0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt8(InputStream &is, int *valueRef) {
    unsigned char arr[1] = {0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedByte(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = ((int)(((short)(byteArray2unsignedShortLE(arr, 0)))));
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(InputStream &is, int *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = ((int)(((short)(byteArray2unsignedShortBE(arr, 0)))));
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16LE(InputStream &is, long *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt16BE(InputStream &is, long *valueRef) {
    unsigned char arr[2] = {0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(InputStream &is, long *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(InputStream &is, long *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntBE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32LE(InputStream &is, unsigned long *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntLE(arr, 0);
    }
    return status;
}

int
FilePersistenceElement::readUnsignedInt32BE(InputStream &is, unsigned long *valueRef) {
    unsigned char arr[4] = {0, 0, 0, 0};
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readBytesChecked(is, arr, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntBE(arr, 0);
    }
    return status;
}

// Positioning

int
FilePersistenceElement::seek(InputStream &is, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOf(is);
    if ( channelRef != NULL ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            channelRef->position(position);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    /// BORROW: result of `byteArrayOf`; valid in this function; never deleted here.
    ByteArrayInputStream *bytesRef = byteArrayOf(is);
    if ( bytesRef != NULL ) {
        if ( position > bytesRef->*_ByteArrayInputStreamFields::end() ) {
            return PERSISTENCE_IO_ERROR;
        }
        bytesRef->*_ByteArrayInputStreamFields::position() = ((int)(position));
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::tell(InputStream &is, long *positionRef) {
    if ( positionRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOf(is);
    if ( channelRef != NULL ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *positionRef = channelRef->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    /// BORROW: result of `byteArrayOf`; valid in this function; never deleted here.
    ByteArrayInputStream *bytesRef = byteArrayOf(is);
    if ( bytesRef != NULL ) {
        *positionRef = bytesRef->*_ByteArrayInputStreamFields::position();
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
FilePersistenceElement::length(InputStream &is, long *lengthRef) {
    if ( lengthRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOf(is);
    if ( channelRef != NULL ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *lengthRef = channelRef->size();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    /// BORROW: result of `byteArrayOf`; valid in this function; never deleted here.
    ByteArrayInputStream *bytesRef = byteArrayOf(is);
    if ( bytesRef != NULL ) {
        *lengthRef = bytesRef->*_ByteArrayInputStreamFields::end();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

int
FilePersistenceElement::seekOutput(OutputStream &os, long position) {
    if ( position < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOf(os);
    if ( channelRef == NULL ) {
        return PERSISTENCE_NOT_SEEKABLE;
    }
    if ( !channelRef->isOpen() ) {
        return PERSISTENCE_IO_ERROR;
    }
    try {
        channelRef->position(position);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException & ) {
        return PERSISTENCE_IO_ERROR;
    }
#endif
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::tellOutput(OutputStream &os, long *positionRef) {
    if ( positionRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOf(os);
    if ( channelRef != NULL ) {
        if ( !channelRef->isOpen() ) {
            return PERSISTENCE_IO_ERROR;
        }
        try {
            *positionRef = channelRef->position();
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const IOException & ) {
            return PERSISTENCE_IO_ERROR;
        }
#endif
        return PERSISTENCE_OK;
    }
    if ( os.instanceOf(ByteArrayOutputStream::CLASS) ) {
        *positionRef = ((ByteArrayOutputStream *)(&os))->size();
        return PERSISTENCE_OK;
    }
    return PERSISTENCE_NOT_SEEKABLE;
}

// Byte arrays

int
FilePersistenceElement::byteArray2signedByte(const unsigned char *arrRef, int start) {
    return ((int)(((signed char)(arrRef[start]))));
}

int
FilePersistenceElement::byteArray2unsignedByte(const unsigned char *arrRef, int start) {
    return ((int)(arrRef[start]));
}

long
FilePersistenceElement::byteArray2unsignedShortLE(const unsigned char *arrRef, int start) {
    return ((long)(arrRef[start])) | (((long)(arrRef[start + 1])) << 8);
}

long
FilePersistenceElement::byteArray2unsignedShortBE(const unsigned char *arrRef, int start) {
    return (((long)(arrRef[start])) << 8) | ((long)(arrRef[start + 1]));
}

unsigned long
FilePersistenceElement::byteArray2unsignedIntLE(const unsigned char *arrRef, int start) {
    return ((unsigned long)(arrRef[start]))
        | (((unsigned long)(arrRef[start + 1])) << 8)
        | (((unsigned long)(arrRef[start + 2])) << 16)
        | (((unsigned long)(arrRef[start + 3])) << 24);
}

unsigned long
FilePersistenceElement::byteArray2unsignedIntBE(const unsigned char *arrRef, int start) {
    return (((unsigned long)(arrRef[start])) << 24)
        | (((unsigned long)(arrRef[start + 1])) << 16)
        | (((unsigned long)(arrRef[start + 2])) << 8)
        | ((unsigned long)(arrRef[start + 3]));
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
FilePersistenceElement::byteArray2signedIntLE(const unsigned char *arrRef, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntLE(arrRef, start));
}

long
FilePersistenceElement::byteArray2signedIntBE(const unsigned char *arrRef, int start) {
    return unsignedToSignedInt(byteArray2unsignedIntBE(arrRef, start));
}

void
FilePersistenceElement::signedInt2byteArrayLE(unsigned char *arrRef, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arrRef[start] = ((unsigned char)(bits & 0xff));
    arrRef[start + 1] = ((unsigned char)((bits >> 8) & 0xff));
    arrRef[start + 2] = ((unsigned char)((bits >> 16) & 0xff));
    arrRef[start + 3] = ((unsigned char)((bits >> 24) & 0xff));
}

void
FilePersistenceElement::signedInt2byteArrayBE(unsigned char *arrRef, int start, long num) {
    const unsigned long bits = ((unsigned long)(num));
    arrRef[start] = ((unsigned char)((bits >> 24) & 0xff));
    arrRef[start + 1] = ((unsigned char)((bits >> 16) & 0xff));
    arrRef[start + 2] = ((unsigned char)((bits >> 8) & 0xff));
    arrRef[start + 3] = ((unsigned char)(bits & 0xff));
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
    channelInputRef(NULL), channelOutputRef(NULL),
    ownedInput(NULL), ownedOutput(NULL), channelPosition(0)
{
}

FilePersistenceElement::FilePersistenceElement(InputStream *inputRef):
    channelInputRef(inputRef), channelOutputRef(NULL),
    ownedInput(NULL), ownedOutput(NULL), channelPosition(0)
{
    long here = 0;
    if ( inputRef != NULL && tell(*inputRef, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::FilePersistenceElement(OutputStream *outputRef):
    channelInputRef(NULL), channelOutputRef(outputRef),
    ownedInput(NULL), ownedOutput(NULL), channelPosition(0)
{
    long here = 0;
    if ( outputRef != NULL && tellOutput(*outputRef, &here) == PERSISTENCE_OK ) {
        channelPosition = here;
    }
}

FilePersistenceElement::~FilePersistenceElement()
{
    FilePersistenceElement::close();
}

FilePersistenceElement *
FilePersistenceElement::open(const char *fileNameRef, OpenMode mode)
{
    if ( fileNameRef == NULL ) {
        return NULL;
    }
    /// OWN: returned to the caller.
    FilePersistenceElement *element = NULL;
    if ( mode == OPEN_WRITE ) {
        /// OWN: deleted in this function, handed to `ownedOutput`.
        FileOutputStream *stream = new FileOutputStream(fileNameRef);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return NULL;
        }
        element = new FilePersistenceElement(stream);
        element->ownedOutput = stream;
    }
    else {
        /// OWN: deleted in this function, handed to `ownedInput`.
        FileInputStream *stream = new FileInputStream(fileNameRef);
        if ( !stream->getFD().valid() ) {
            delete stream;
            return NULL;
        }
        element = new FilePersistenceElement(stream);
        element->ownedInput = stream;
    }
    return element;
}

FilePersistenceElement *
FilePersistenceElement::ofBytes(const unsigned char *dataRef, int length)
{
    /// OWN: handed to `ownedInput`.
    InputStream *stream = new ByteArrayInputStream(dataRef, length);
    /// OWN: returned to the caller.
    FilePersistenceElement *element = new FilePersistenceElement(stream);
    element->ownedInput = stream;
    return element;
}

BOOLEAN
FilePersistenceElement::isSeekable()
{
    long here = 0;
    if ( channelInputRef != NULL ) {
        return length(*channelInputRef, &here) == PERSISTENCE_OK;
    }
    return channelOutputRef != NULL && channelOf(*channelOutputRef) != NULL;
}

int
FilePersistenceElement::position(long *offsetRef)
{
    if ( offsetRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *offsetRef = channelPosition;
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::seek(long offset)
{
    if ( offset < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    int status = PERSISTENCE_IO_ERROR;
    if ( channelInputRef != NULL ) {
        long total = 0;
        if ( length(*channelInputRef, &total) == PERSISTENCE_OK && offset > total ) {
            return PERSISTENCE_END_OF_STREAM;
        }
        status = seek(*channelInputRef, offset);
    }
    else if ( channelOutputRef != NULL ) {
        status = seekOutput(*channelOutputRef, offset);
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
    if ( channelInputRef == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    long total = 0;
    if ( length(*channelInputRef, &total) == PERSISTENCE_OK ) {
        if ( channelPosition + count > total ) {
            seek(total);
            return PERSISTENCE_END_OF_STREAM;
        }
        return seek(channelPosition + count);
    }
    long skipped = 0;
    while ( skipped < count ) {
        long done = channelInputRef->skip(count - skipped);
        if ( done <= 0 ) {
            if ( channelInputRef->read() < 0 ) {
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
FilePersistenceElement::length(long *sizeRef)
{
    if ( sizeRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    *sizeRef = -1;
    if ( channelInputRef != NULL ) {
        if ( length(*channelInputRef, sizeRef) != PERSISTENCE_OK ) {
            *sizeRef = -1;
        }
        return PERSISTENCE_OK;
    }
    /// BORROW: result of `channelOf`; valid in this function; never deleted here.
    FileChannel *channelRef = channelOutputRef == NULL ? NULL : channelOf(*channelOutputRef);
    if ( channelRef != NULL && channelRef->isOpen() ) {
        try {
            *sizeRef = channelRef->size();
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
FilePersistenceElement::readFully(unsigned char *bufferRef, int count)
{
    if ( channelInputRef == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    int done = 0;
    const int status = readBytesChecked(*channelInputRef, bufferRef, count, &done);
    channelPosition += done;
    return status;
}

int
FilePersistenceElement::readByteOrEnd()
{
    if ( channelInputRef == NULL ) {
        return -1;
    }
    const int value = channelInputRef->read();
    if ( value >= 0 ) {
        channelPosition++;
    }
    return value;
}

int
FilePersistenceElement::writeFully(const unsigned char *bufferRef, int count)
{
    if ( channelOutputRef == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = writeBytesChecked(*channelOutputRef, bufferRef, count);
    if ( status == PERSISTENCE_OK ) {
        channelPosition += count;
    }
    return status;
}

void
FilePersistenceElement::reverseScalar(unsigned char *arrRef, int size)
{
    int i;
    for ( i = 0; i < size / 2; i++ ) {
        const unsigned char swap = arrRef[i];
        arrRef[i] = arrRef[size - 1 - i];
        arrRef[size - 1 - i] = swap;
    }
}

void
FilePersistenceElement::double2byteArrayLE(unsigned char *arrRef, int start, double num)
{
    unsigned char host[8];
    memcpy(host, &num, sizeof(double));
    reorderHostBytes(host, arrRef + start, 8);
}

int
FilePersistenceElement::readInt8(int *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt8(int *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedByte(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16LE(int *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // Sign extended, as Java's (short) cast (int has 32 bits off DOS)
        *valueRef = (int)(short)byteArray2signedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt16BE(int *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        // Sign extended, as Java's (short) cast (int has 32 bits off DOS)
        *valueRef = (int)(short)byteArray2signedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16LE(long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt16BE(long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 2);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedShortBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32LE(long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt32BE(long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2signedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32LE(unsigned long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readUInt32BE(unsigned long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2unsignedIntBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readInt64LE(long long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
#ifdef VSDK_HAS_LONG_LONG
        const unsigned long long low = byteArray2unsignedIntLE(scalar, 0);
        const unsigned long long high = byteArray2unsignedIntLE(scalar, 4);
        *valueRef = ((long long)((high << 32) | low));
#else
        *valueRef = ((long long)(byteArray2signedIntLE(scalar, 0)));
#endif
    }
    return status;
}

int
FilePersistenceElement::readInt64BE(long long *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
#ifdef VSDK_HAS_LONG_LONG
        const unsigned long long high = byteArray2unsignedIntBE(scalar, 0);
        const unsigned long long low = byteArray2unsignedIntBE(scalar, 4);
        *valueRef = ((long long)((high << 32) | low));
#else
        *valueRef = ((long long)(byteArray2signedIntBE(scalar, 4)));
#endif
    }
    return status;
}

int
FilePersistenceElement::readFloat32LE(float *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2floatLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat32BE(float *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 4);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2floatBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64LE(double *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2doubleLE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readFloat64BE(double *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 8);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = byteArray2doubleBE(scalar, 0);
    }
    return status;
}

int
FilePersistenceElement::readBoolean(BOOLEAN *valueRef)
{
    if ( valueRef == NULL ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    const int status = readFully(scalar, 1);
    if ( status == PERSISTENCE_OK ) {
        *valueRef = scalar[0] != 0;
    }
    return status;
}

int
FilePersistenceElement::readBytes(unsigned char *bufferRef, int offset, int count)
{
    if ( bufferRef == NULL || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return readFully(bufferRef + offset, count);
}

int
FilePersistenceElement::readFixedSizeAsciiString(int size, String *textRef)
{
    if ( textRef == NULL || size < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    /// OWN: deleted in this function.
    char *bytes = ((char *)(malloc(((size_t)(size)) + 1)));
    if ( bytes == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    const int status = readFully(((unsigned char *)(bytes)), size);
    bytes[size] = '\0';
    if ( status == PERSISTENCE_OK ) {
        *textRef = bytes;
    }
    free(bytes);
    return status;
}

int
FilePersistenceElement::readDelimited(const unsigned char *separatorsRef, int separatorsLength, BOOLEAN untilEnd,
                                      String *textRef)
{
    if ( textRef == NULL || separatorsRef == NULL || separatorsLength < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    ArrayList<unsigned char> bytes(64);
    int value = readByteOrEnd();
    const BOOLEAN empty = value < 0;
    while ( value >= 0 && !isInSet(((unsigned char)(value)), separatorsRef, separatorsLength) ) {
        if ( value != '\r' || separatorsRef[0] != '\n' ) {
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
    /// OWN: deleted in this function.
    char *msg = ((char *)(malloc(count + 1)));
    if ( msg == NULL ) {
        return PERSISTENCE_IO_ERROR;
    }
    for ( long int i = 0; i < bytes.size(); i++ ) {
        msg[i] = ((char)(bytes.get(i)));
    }
    msg[count] = '\0';
    *textRef = msg;
    free(msg);
    return PERSISTENCE_OK;
}

int
FilePersistenceElement::readAsciiString(String *textRef)
{
    const unsigned char terminator[1] = {0x00};
    return readDelimited(terminator, 1, FALSE, textRef);
}

int
FilePersistenceElement::readUtf8String(String *textRef)
{
    return readAsciiString(textRef);
}

int
FilePersistenceElement::readAsciiLine(String *textRef)
{
    const unsigned char terminator[1] = {'\n'};
    return readDelimited(terminator, 1, TRUE, textRef);
}

int
FilePersistenceElement::readUtf8Line(String *textRef)
{
    return readAsciiLine(textRef);
}

int
FilePersistenceElement::readAsciiToken(const unsigned char *separatorsRef, int separatorsLength, String *textRef)
{
    return readDelimited(separatorsRef, separatorsLength, TRUE, textRef);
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
FilePersistenceElement::writeBytes(const unsigned char *bufferRef, int offset, int count)
{
    if ( bufferRef == NULL || offset < 0 || count < 0 ) {
        return PERSISTENCE_INVALID_ARGUMENT;
    }
    return writeFully(bufferRef + offset, count);
}

int
FilePersistenceElement::writeText(const char *textRef, unsigned char terminator)
{
    const int count = textRef == NULL ? 0 : ((int)(strlen(textRef)));
    int status = writeFully(((const unsigned char *)(textRef == NULL ? "" : textRef)), count);
    if ( status == PERSISTENCE_OK ) {
        scalar[0] = terminator;
        status = writeFully(scalar, 1);
    }
    return status;
}

int
FilePersistenceElement::writeAsciiString(const char *textRef)
{
    return writeText(textRef, 0x00);
}

int
FilePersistenceElement::writeUtf8String(const char *textRef)
{
    return writeText(textRef, 0x00);
}

int
FilePersistenceElement::writeAsciiLine(const char *textRef)
{
    return writeText(textRef, '\n');
}

int
FilePersistenceElement::writeUtf8Line(const char *textRef)
{
    return writeText(textRef, '\n');
}

int
FilePersistenceElement::flush()
{
    return channelOutputRef == NULL ? PERSISTENCE_OK : flushChecked(*channelOutputRef);
}

int
FilePersistenceElement::close()
{
    int status = PERSISTENCE_OK;
    if ( channelInputRef != NULL ) {
        channelInputRef->close();
        delete ownedInput;
    }
    if ( channelOutputRef != NULL ) {
        status = closeChecked(*channelOutputRef);
        delete ownedOutput;
    }
    channelInputRef = NULL;
    channelOutputRef = NULL;
    ownedInput = NULL;
    ownedOutput = NULL;
    return status;
}
