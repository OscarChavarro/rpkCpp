package vsdk.toolkit.io;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.VSDK;

/**
A `PersistenceElement` in VitralSDK is a software element with
algorithms and data structures (i.e. a class) with the specific functionality
of providing persistence operations for a data Entity.

The PersistenceElement abstract class provides an interface for *Persistence
style classes. This serves three purposes:
  - To help in design level organization of persistence classes (this eases the
    study of the class hierarchy)
  - To provide a place to locate operations common to all persistence classes 
    and persistence private utility/supporting classes.  In particular, this 
    class contains basic low level persistence operations for converting bit 
    streams from and to basic numeric data types. The conversions compose
    the values from their bytes with shifts, so they give the same result
    on little-endian and big-endian hardware.
  - To provide means of accessing some operating system's native library
    files and other basic file system management.

The private "Direct" methods convert the bytes in little-endian order and
the "Invert" ones in big-endian order.
*/
public abstract class PersistenceElement {
    // Those are not thread safe / re-entrant... each different thread should
    // use its own arrays
    private static final byte byteBuffer1byte[] = new byte[1];
    private static final byte byteBuffer2byte[] = new byte[2];
    private static final byte byteBuffer4byte[] = new byte[4];
    private static final byte byteBuffer8byte[] = new byte[8];
    
    // Long int should use an 8-sized array, not a 4-sized. Check.
    private static final byte[] bytesForLong = new byte[4];

    private static int
    signedByte2unsignedInteger(byte value)
    {
        return value & 0xFF;
    }

    public static int
    readByteInt(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer1byte);
        return (int)byteBuffer1byte[0];
    }

    public static int
    readByteUnsignedInt(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer1byte);
        return VSDK.signedByte2unsignedInteger(byteBuffer1byte[0]);
    }

    public static void
    writeByte(OutputStream os, byte value) throws Exception
    {
        byteBuffer1byte[0] = value;
        writeBytes(os, byteBuffer1byte);
    }

    public static void
    writeBool(OutputStream os, boolean value) throws Exception
    {
        writeByte(os, (byte)(value ? 1 : 0));
    }

    /**
    Given a previously initialized array of bytes, this method fills it
    with information readed from the given input stream.  If it is not
    enough information to read, this method generates an Exception.
    @param is
    @param bytesBuffer
    @throws java.lang.Exception
    */
    public static void
    readBytes(InputStream is, byte[] bytesBuffer) throws Exception
    {
        if ( bytesBuffer == null ) {
            throw new IllegalArgumentException("bytesBuffer can not be null");
        }

        int offset = 0;
        int numRead = 0;
        int length = bytesBuffer.length;
        do {
            numRead = is.read(bytesBuffer, 
                              offset, (length-offset));
            if ( numRead <= 0 ) {
                break;
            }
            offset += numRead;
        } while( offset < length && numRead >= 0 ); 

        if ( offset < length ) {
            throw new java.io.EOFException(
                "Could not read requested length (" + offset + "/" + length + ")");
        }
    }

    /**
    Given a previously initialized array of bytes, this method fills it
    with information readed from the given input stream.  If it is not
    enough information to read, this method generates an Exception.
    @param is
    @param bytesBuffer
    */
    public static void
    readBytes(InputStream is, byte[] bytesBuffer, int length)
    {
        if ( bytesBuffer == null || length < 0 ) {
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::readBytes", String.format("%s", "invalid buffer"));
            return;
        }

        int offset = 0;
        int numRead = 0;
        do {
            try {
                numRead = is.read(bytesBuffer, offset, (length-offset));
            }
            catch (Exception e) {
                numRead = -1;
            }
            if ( numRead <= 0 ) {
                break;
            }
            offset += numRead;
        } while( offset < length && numRead >= 0 );

        if ( offset < length ) {
            for ( int i = offset; i < length; i++ ) {
                bytesBuffer[i] = 0;
            }
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::readBytes", String.format("could not read requested length (%d/%d)", offset, length));
        }
    }
    
    /**
    Given a previously initialized array of bytes, this method writes it
    with information readed from the given output stream.  If it is not
    enough information to read, this method generates an Exception.
    @param os
    @param bytesBuffer
    @throws java.lang.Exception
    */
    public static void
    writeBytes(OutputStream os, byte[] bytesBuffer) throws Exception
    {
        os.write(bytesBuffer, 0, bytesBuffer.length);
    }

    /**
    Given a previously initialized array of bytes, this method writes it
    with information readed from the given output stream.  If it is not
    enough information to read, this method generates an Exception.
    @param os
    @param bytesBuffer
    */
    public static void
    writeBytes(OutputStream os, byte[] bytesBuffer, int length)
    {
        if ( bytesBuffer == null || length < 0 ) {
            Logger.reportMessage(null, Logger.ERROR, "PersistenceElement::writeBytes", String.format("%s", "invalid arguments"));
            return;
        }
        if ( length == 0 ) {
            return;
        }
        try {
            os.write(bytesBuffer, 0, length);
        }
        catch (Exception ignored) {
        }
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
    private static void signedShort2byteArrayDirect(
        byte outArrayToBeExported[], 
        final int inStartIndexInsideArray, 
        final int inNumberToConvert)
    {
        int i;
        int length = 2;

        // Convert number to array
        for ( i = 0; i < length; i++ ) {
            byteBuffer2byte[i] = 
                (byte)((inNumberToConvert & (0xFF << 8*i)) >> 8*i);
        }

        // Export subarray to end array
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
    private static void signedShort2byteArrayInvert(
        byte outArrayToBeExported[], 
        int inStartIndexInsideArray, 
        int inNumberToConvert)
    {
        int i;
        int lenght = 2;

        // Convert number to array
        for ( i = 0; i < lenght; i++ ) {
            byteBuffer2byte[lenght-i-1] = 
                (byte)((inNumberToConvert & (0xFF << 8*i)) >> 8*i);
        }

        // Export subarray to end array
        int cnt;
        for ( i = inStartIndexInsideArray, cnt = 0; 
            i < (inStartIndexInsideArray + lenght); 
            i++, cnt++ ) {
            outArrayToBeExported[i] = byteBuffer2byte[cnt];
        }
    }

    private static int byteArray2signedShortDirect(byte[] arr, int start) {
        int low = arr[start] & 0xff;
        int high = arr[start+1] & 0xff;
        return ( high << 8 | low );
    }

    private static int byteArray2signedShortInvert(byte[] arr, int start) {
        int low = arr[start] & 0xff;
        int high = arr[start+1] & 0xff;
        return ( low << 8 | high );
    }

    private static long byteArray2longDirect(byte[] arr, int start) {
        int i;
        int len = 4;
        int cnt = 0;
        byte[] tmp = new byte[len];
        for ( i = start; i < (start + len); i++ ) {
            tmp[cnt] = arr[i];
            cnt++;
        }
        long accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return accum;
    }

    private static void signedInt2byteArrayDirect(
        byte arr[],
        int start, 
        long num) {
        
        int i;
        int len = 4;
        byte[] tmp = new byte[len];

        // Convert number to array
        for ( i = 0; i < len; i++ ) {
            tmp[i] = (byte)((num & (0xFF << 8*i)) >> 8*i);
        }

        // Export subarray to end array
        int cnt;
        for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
            arr[i] = tmp[cnt];
        }
    }

    private static void signedInt2byteArrayInvert(
        byte[] arr, int start, long num) {
        int i;
        int len = 4;
        byte[] tmp = new byte[len];

        // Convert number to array
        for ( i = 0; i < len; i++ ) {
            tmp[len-i-1] = (byte)((num & (0xFF << 8*i)) >> 8*i);
        }

        // Export subarray to end array
        int cnt;
        for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
            arr[i] = tmp[cnt];
        }
    }

    private static long byteArray2longInvert(byte[] arr, int start) {
        int i;
        int len = 4;
        int cnt = 3;
        byte[] tmp = new byte[len];
        for ( i = start; i < (start + len); i++ ) {
            tmp[cnt] = arr[i];
            cnt--;
        }
        long accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return accum;
    }

    private static float byteArray2floatDirect(byte[] arr, int start) {
        int i;
        int len = 4;
        int cnt;
        byte[] tmp = new byte[len];

        for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
            tmp[cnt] = arr[i];
        }
        int accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static double byteArray2doubleDirect(byte[] arr, int start) {
        int i;
        int len = 8;
        int cnt;
        byte[] tmp = new byte[len];

        for ( i = start, cnt = 0; i < (start + len); i++, cnt++ ) {
            tmp[cnt] = arr[i];
        }
        long accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return Double.longBitsToDouble(accum);
    }

    private static float byteArray2floatInvert(byte[] arr, int start) {
        int i;
        int len = 4;
        int cnt = 3;
        byte[] tmp = new byte[len];
        for ( i = start; i < (start + len); i++ ) {
            tmp[cnt] = arr[i];
            cnt--;
        }
        int accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 32; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static double byteArray2doubleInvert(byte[] arr, int start) {
        int i;
        int len = 8;
        int cnt = 7;
        byte[] tmp = new byte[len];
        for ( i = start; i < (start + len); i++ ) {
            tmp[cnt] = arr[i];
            cnt--;
        }
        long accum = 0;
        i = 0;
        for ( int shiftBy = 0; shiftBy < 64; shiftBy += 8 ) {
            accum |= ( (long)( tmp[i] & 0xff ) ) << shiftBy;
            i++;
        }
        return Double.longBitsToDouble(accum);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return integer representation for given bit stream on big endian order
    */
    public static int byteArray2signedShortBE(byte arr[], int start) {
        return byteArray2signedShortInvert(arr, start);
    }

    public static void signedShort2byteArrayBE(byte[] arr, int start, int num) {
        signedShort2byteArrayInvert(arr, start, num);
    }

    public static void signedShort2byteArrayLE(byte[] arr, int start, int num) {
        signedShort2byteArrayDirect(arr, start, num);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return integer representation for given bit stream on little endian order
    */
    public static int byteArray2signedShortLE(byte[] arr, int start) {
        return byteArray2signedShortDirect(arr, start);
    }


    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return long integer representation for given bit stream on big endian order
    */
    public static long byteArray2longBE(byte[] arr, int start) {
        return byteArray2longInvert(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return long integer representation for given bit stream on little
    endian order
    */
    public static long byteArray2longLE(byte[] arr, int start) {
        return byteArray2longDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return single precision float number representation for given bit stream
    on big endian order
    */
    public static float byteArray2floatBE(byte[] arr, int start) {
        return byteArray2floatInvert(arr, start);
    }

    public static void float2byteArrayBE(byte[] arr, int start, float num) {
        long a = Float.floatToIntBits(num);
        signedInt2byteArrayInvert(arr, start, a);
    }

    public static void float2byteArrayLE(byte[] arr, int start, float num) {
        long a = Float.floatToIntBits(num);
        signedInt2byteArrayDirect(arr, start, a);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return single precision float representation for given bit stream on 
    little endian order
    */
    public static float byteArray2floatLE(byte[] arr, int start) {
        return byteArray2floatDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the 
    original data
    @param arr
    @param start
    @return double precission float representation for given bit stream on 
    little endian order
    */
    public static double byteArray2doubleLE(byte[] arr, int start) {
        return byteArray2doubleDirect(arr, start);
    }
    
    /**
    @param arr    
    @param start    
    @return double precission float representation for given bit stream on 
    bit endian order
    */
    public static double byteArray2doubleBE(byte arr[], int start) {
        return byteArray2doubleInvert(arr, start);
    }

    public static int readSignedShortLE(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer2byte);
        return byteArray2signedShortLE(byteBuffer2byte, 0);
    }

    public static int readSignedShortBE(InputStream is) throws Exception
    {
        byte arr[] = new byte[2];
        readBytes(is, arr);
        return byteArray2signedShortBE(arr, 0);
    }

    public static void writeSignedShortBE(OutputStream os, int num) throws Exception
    {
        signedShort2byteArrayBE(byteBuffer2byte, 0, num);
        writeBytes(os, byteBuffer2byte);
    }

    public static void writeSignedShortLE(OutputStream os, int num) throws Exception
    {
        signedShort2byteArrayLE(byteBuffer2byte, 0, num);
        writeBytes(os, byteBuffer2byte);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    @param is
    @return 
    @throws java.lang.Exception
    */
    public static long readLongLE(InputStream is) throws Exception
    {
        readBytes(is, bytesForLong);
        return byteArray2longLE(bytesForLong, 0);
    }

    public static void writeInt32LE(OutputStream os, int num) throws Exception
    {
        writeLongLE(os, num);
    }

    public static void writeInt64LE(OutputStream os, long num) throws Exception
    {
        int low = (int)(num & 0xFFFFFFFFL);
        int high = (int)((num >>> 32) & 0xFFFFFFFFL);
        writeInt32LE(os, low);
        writeInt32LE(os, high);
    }

    public static void writeDoubleLE(OutputStream os, double num) throws Exception
    {
        long bits = Double.doubleToLongBits(num);
        writeInt64LE(os, bits);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    @param is
    @return 
    @throws java.lang.Exception
    */
    public static long readLongBE(InputStream is) throws Exception
    {
        readBytes(is, bytesForLong);
        return byteArray2longBE(bytesForLong, 0);
    }
    
    public static float readFloatLE(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer4byte);
        return byteArray2floatLE(byteBuffer4byte, 0);
    }

    public static double readDoubleLE(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer8byte);
        return byteArray2doubleLE(byteBuffer8byte, 0);
    }

    public static double readDoubleBE(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer8byte);
        return byteArray2doubleBE(byteBuffer8byte, 0);
    }

    public static float readFloatBE(InputStream is) throws Exception
    {
        readBytes(is, byteBuffer4byte);
        return byteArray2floatBE(byteBuffer4byte, 0);
    }

    public static void writeFloatBE(OutputStream os, float num)
        throws Exception
    {
        float2byteArrayBE(byteBuffer4byte, 0, num);
        writeBytes(os, byteBuffer4byte);
    }

    public static void writeFloatLE(OutputStream os, float num)
        throws Exception
    {
        float2byteArrayLE(byteBuffer4byte, 0, num);
        writeBytes(os, byteBuffer4byte);
    }

    public static void writeLongBE(OutputStream os, long num)
        throws Exception
    {
        signedInt2byteArrayInvert(bytesForLong, 0, num);
        writeBytes(os, bytesForLong);
    }

    public static void writeLongLE(OutputStream os, long num)
        throws Exception
    {
        signedInt2byteArrayDirect(bytesForLong, 0, num);
        writeBytes(os, bytesForLong);
    }

    public static String
    readAsciiFixedSizeString(InputStream is, int size) throws Exception
    {
        if ( size <= 0 ) {
            return "";
    	}
        
        // Old implementation: check if it is more ineficient and-or
        // equivalent
        /*
        byte bytesForString[] = new byte[size+1];
        readBytes(is, bytesForString);

        String msg = "";
        
        char letter;
        int i;

        for ( i = 0; i < size && bytesForString[i] != 0x00; i++ ) {
            letter = (char)bytesForString[i];
            if ( letter != 0x00 ) {
                msg = msg + letter;
            }
        }
        */

        // Alternative implementation by Leidy Lozano:        
        byte bytesForString[] = new byte[size];
        readBytes(is, bytesForString);
        
        String msg = new String(bytesForString, "UTF-8");
        
        byte skip[] = new byte[1];
        readBytes(is, skip);
        
        return msg;
        
    }

    /**
    Reads a string ended by a null character, each byte as the character of
    its ISO-8859-1 code.
    @throws java.io.EOFException if the stream ends before the null character
    */
    public static String readAsciiString(InputStream is) throws Exception
    {
        StringBuilder text = new StringBuilder();
        int character = readTextByte(is);
        while ( character != 0x00 ) {
            text.append((char)character);
            character = readTextByte(is);
        }
        return text.toString();
    }

    /**
    Reads a UTF-8 string ended by a null character.
    @throws java.io.EOFException if the stream ends before the null character
    */
    public static String readUtf8String(InputStream is) throws Exception
    {
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        int character = readTextByte(is);
        while ( character != 0x00 ) {
            text.write(character);
            character = readTextByte(is);
        }
        return text.toString(StandardCharsets.UTF_8);
    }

    /**
    @param arr the two bytes of a character of the UTF-8 encoding
    @return the character, or null if they are not the encoding of a
    character of two bytes
    */
    public static String buildUtf8Char(byte arr[])
    {
        int a = signedByte2unsignedInteger(arr[0]);
        int b = signedByte2unsignedInteger(arr[1]);
        if ( (a >> 5) != 0x06 || (b >> 6) != 0x02 ) {
            return null;
        }
        return new String(arr, 0, 2, StandardCharsets.UTF_8);
    }

    /**
    Reads a line of UTF-8 text, as `readAsciiLine` does.
    @throws java.io.EOFException if the stream is at its end
    */
    public static String readUtf8Line(InputStream is) throws Exception
    {
        return new String(readLineBytes(is), StandardCharsets.UTF_8);
    }

    /**
    Reads a line: the bytes up to the next '\n', without the '\r's, each byte
    as the character of its ISO-8859-1 code. The last line of the stream may
    lack its '\n'.
    @throws java.io.EOFException if the stream is at its end
    */
    public static String readAsciiLine(InputStream is) throws Exception
    {
        return new String(readLineBytes(is), StandardCharsets.ISO_8859_1);
    }

    private static int readTextByte(InputStream is) throws Exception
    {
        int character = is.read();
        if ( character < 0 ) {
            throw new java.io.EOFException(
                "The stream ends before the end of the string");
        }
        return character;
    }

    private static byte[] readLineBytes(InputStream is) throws Exception
    {
        int character = is.read();
        if ( character < 0 ) {
            throw new java.io.EOFException("There is no line to read");
        }
        ByteArrayOutputStream line = new ByteArrayOutputStream();
        while ( character >= 0 && character != '\n' ) {
            if ( character != '\r' ) {
                line.write(character);
            }
            character = is.read();
        }
        return line.toByteArray();
    }

    private static boolean isInSet(byte key, byte[] set, int setLength)
    {
        for ( int i = 0; i < setLength; i++ ) {
            if ( key == set[i] ) {
                return true;
            }
        }
        return false;
    }

    /**
    Reads the bytes up to the next separator, each one as the character of
    its ISO-8859-1 code. The separator is read and dropped.
    @throws java.io.EOFException if the stream ends before a separator
    */
    public static String readAsciiToken(InputStream is, byte separators[]) throws Exception
    {
        byte character[] = new byte[1];
        StringBuilder msg = new StringBuilder("");

        do {
            readBytes(is, character);
            if ( !isInSet(character[0], separators, separators.length) ) {
                msg.append((char)(character[0] & 0xff));
            }
        } while ( !isInSet(character[0], separators, separators.length) );

        return msg.toString();
    }

    /**
    Reads the bytes up to the next of the first `separatorsLength`
    separators, as `readAsciiToken(is, separators)`, but it stops too at a
    null character or at the end of the stream.
    */
    public static String readAsciiToken(InputStream is, byte[] separators, int separatorsLength)
    {
        byte[] character = new byte[1];
        StringBuilder bytes = new StringBuilder("");

        do {
            readBytes(is, character, 1);
            if ( character[0] == 0x00 ) {
                break;
            }
            if ( !isInSet(character[0], separators, separatorsLength) ) {
                bytes.append((char)(character[0] & 0xff));
            }
        } while ( !isInSet(character[0], separators, separatorsLength) );

        return bytes.toString();
    }

    public static void
    writeAsciiString(OutputStream writer, String cad)
        throws Exception
    {
        String text = cad == null ? "" : cad;
        byte[] arr = text.getBytes(StandardCharsets.UTF_8);
        writeBytes(writer, arr, arr.length);

        byte[] end = new byte[1];
        end[0] = '\0';
        writeBytes(writer, end, 1);
    }

    public static void
    writeUtf8String(OutputStream writer, String cad) throws Exception
    {
        String text = cad == null ? "" : cad;
        byte[] arr = text.getBytes(StandardCharsets.UTF_8);
        writeBytes(writer, arr, arr.length);

        byte[] end = new byte[1];
        end[0] = '\0';
        writeBytes(writer, end, 1);
    }

    public static void
    writeAsciiLine(OutputStream writer, String cad)
        throws Exception
    {
        String text = cad == null ? "" : cad;
        byte[] arr = text.getBytes(StandardCharsets.UTF_8);
        writeBytes(writer, arr, arr.length);

        byte[] end = new byte[1];
        end[0] = '\n';
        writeBytes(writer, end, 1);
    }

    public static void
    writeUtf8Line(OutputStream writer, String cad)
        throws Exception
    {
        String text = cad == null ? "" : cad;
        byte[] arr = text.getBytes(StandardCharsets.UTF_8);
        writeBytes(writer, arr, arr.length);

        byte[] end = new byte[1];
        end[0] = '\n';
        writeBytes(writer, end, 1);
    }

    private static String duplicateCString(String text)
    {
        String source = text == null ? "" : text;
        return new String(source);
    }

    private static String joinCString3(String first, String second, String third)
    {
        String firstText = first == null ? "" : first;
        String secondText = second == null ? "" : second;
        String thirdText = third == null ? "" : third;
        return firstText + secondText + thirdText;
    }

    private static boolean containsExistingLibrary(String pathList, char pathSeparator, String nativeLibname)
    {
        if ( pathList == null || nativeLibname == null || nativeLibname.isEmpty() ) {
            return false;
        }

        int start = 0;
        while ( start <= pathList.length() ) {
            int separatorIndex = pathList.indexOf(pathSeparator, start);
            if ( separatorIndex < 0 ) {
                separatorIndex = pathList.length();
            }

            String token = pathList.substring(start, separatorIndex);
            if ( !token.isEmpty() ) {
                String fullPath = joinCString3(token, "/", nativeLibname);
                File candidate = new File(fullPath);
                if ( candidate.exists() && candidate.canRead() && candidate.isFile() ) {
                    return true;
                }
            }

            if ( separatorIndex >= pathList.length() ) {
                break;
            }
            start = separatorIndex + 1;
        }

        return false;
    }

    /**
    Given the name of a native library, this method tries to determine
    whether it is available or not.  Takes into account the cross-platform
    differences, and it is supposed to check if a System.loadLibrary
    call for given library will succeed or not.

    Use this method to anticipate any problem before it fails, so a better
    user feedback instruction can be given instead of waiting for an exception
    to be thrown.  Some libraries, as JOGL fails to return to the application
    the exception of a failed System.loadLibrary, so this method is useful
    in bettering the user feedback for this kind of circumstance.
    @param libname
    @return true if library is available
    */
    public static boolean verifyLibrary(String libname) {
        String nativeLibname = System.mapLibraryName(libname);
        String paths = System.getProperty("java.library.path");
        String os = System.getProperty("os.name").toLowerCase();

        if ( os.startsWith("linux") || os.startsWith("solaris") ||
             os.startsWith("unix") ) {
            paths = paths.concat(":/lib");
            paths = paths.concat(":/usr/lib");
            paths = paths.concat(":/usr/local/lib");
            paths = paths.concat(":/usr/X11R6/lib");
            paths = paths.concat(":/usr/X11R6/lib64");
            paths = paths.concat(":/usr/openwin/lib");
            paths = paths.concat(":/usr/dt/lib");
            paths = paths.concat(":/lib64");
            paths = paths.concat(":/usr/lib64");
            paths = paths.concat(":/usr/local/lib64");
            paths = paths.concat(":" + System.getenv("LD_LIBRARY_PATH"));
        }

        char separator = File.pathSeparatorChar;
        return containsExistingLibrary(paths, separator, nativeLibname);
    }

    public static boolean
    checkDirectory(String dirName)
    {
        if ( dirName == null || dirName.isEmpty() ) {
            System.err.print("Directory name is empty.\n");
            return false;
        }

        File directory = new File(dirName);
        if ( directory.exists() && !directory.isDirectory() ) {
            System.err.printf(
                "Directory %s can not be created, because a file with that name already exists (not overwriten).\n",
                dirName);
            return false;
        }

        if ( !directory.exists() ) {
            if ( !directory.mkdirs() ) {
                System.err.printf(
                    "Directory %s can not be created, check permisions and available free disk space.\n",
                    dirName);
                return false;
            }
        }

        if ( !directory.canRead() || !directory.canWrite() ) {
            System.err.printf(
                "Directory %s is not accessible for read/write operations.\n",
                dirName);
            return false;
        }

        return true;
    }

    /**
    Given a filename, this method extract its extension and return it.
    \todo : This method will fail when directory path or filename contains
    more than one dot.  Needs to be fixed.
    @param fd
    @return file extension
    */
    protected static String extractExtensionFromFile(File fd)
    {
        String javaFilename = fd.getName();
        if ( javaFilename == null || javaFilename.isEmpty() ) {
            return duplicateCString("");
        }

        String extension = javaFilename;
        int cursor = 0;
        while ( true ) {
            int dot = javaFilename.indexOf('.', cursor);
            if ( dot < 0 ) {
                break;
            }
            extension = javaFilename.substring(dot + 1);
            cursor = dot + 1;
        }

        return duplicateCString(extension);
    }

}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
