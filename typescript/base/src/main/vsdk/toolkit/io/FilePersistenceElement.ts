import { InputStream } from "../../../java/io/InputStream.js";
import { OutputStream } from "../../../java/io/OutputStream.js";
import { ByteArrayInputStream } from "../../../java/io/ByteArrayInputStream.js";
import { ByteArrayOutputStream } from "../../../java/io/ByteArrayOutputStream.js";
import type { FileDescriptor } from "../../../java/io/FileDescriptor.js";
import { IOException } from "../../../java/io/IOException.js";
import type { FileChannel } from "../../../java/nio/channels/FileChannel.js";
import { Float } from "../../../java/lang/Float.js";
import { Double } from "../../../java/lang/Double.js";
import { VSDK } from "../common/VSDK.js";
import { Logger } from "../common/logging/Logger.js";
import { EOFException } from "../../../java/io/EOFException.js";
import { IllegalArgumentException } from "../../../java/lang/IllegalArgumentException.js";
import { PersistenceStatus } from "./PersistenceStatus.js";
import type { PersistenceElement, PersistenceLabelType } from "./PersistenceElement.js";
import { PersistenceLabel } from "./PersistenceLabel.js";

/**
The streams over a file (`FileInputStream` and `FileOutputStream`), which live
in `@vitral/fs`: they are told apart by their `getFD` and `getChannel`.
*/
interface FileStream {
    getFD(): FileDescriptor;
    getChannel(): FileChannel;
}

function fileStreamOf(stream: InputStream | OutputStream): FileStream | null {
    const candidate = stream as Partial<FileStream>;
    return typeof candidate.getFD === "function" && typeof candidate.getChannel === "function"
        ? (candidate as FileStream)
        : null;
}

/** The channel of a file stream, or null for other streams. */
function channelOf(stream: InputStream | OutputStream): FileChannel | null {
    return fileStreamOf(stream)?.getChannel() ?? null;
}

/** False for a file stream whose file is not open. */
function isOpen(stream: InputStream | OutputStream): boolean {
    return fileStreamOf(stream)?.getFD().valid() ?? true;
}

/**
Runs an operation over a stream.
@return PERSISTENCE_IO_ERROR when it throws `IOException`, PERSISTENCE_OK
otherwise
*/
function attempt(operation: () => void): PersistenceStatus {
    try {
        operation();
    } catch (error) {
        if (!(error instanceof IOException)) {
            throw error;
        }
        return PersistenceStatus.PERSISTENCE_IO_ERROR;
    }
    return PersistenceStatus.PERSISTENCE_OK;
}

/**
Port of `vsdk.toolkit.io.FilePersistenceElement`: the `PersistenceElement` of
`java.io` streams and memory buffers.

An instance reads one `InputStream` or writes one `OutputStream`, or reads a
memory buffer (`ofBytes`). The streams over a file (`FileInputStream`,
`FileOutputStream`, through their `FileChannel`), a `ByteArrayInputStream`
and a memory buffer can seek; other streams can not, but they still count
the bytes that went through them.

The class also keeps, as static methods, the low level operations every
persistence class used before `PersistenceElement` became an interface:
conversions between bit streams and the basic numeric data types (composed
with shifts, so they give the same result on little-endian and big-endian
hardware), texts over `java.io` streams, and the checked operations, which
return a `PersistenceStatus`. Persistence classes that still use them extend
this class and call its constructor without arguments.

The private "Direct" methods convert the bytes in little-endian order and
the "Invert" ones in big-endian order.

This class is the platform-neutral half of the Java original: the methods
bound to `java.io.File` (`checkDirectory`, `extractExtensionFromFile`) and
the opening of local files live in the `@vitral/fs` subclass of the same
name, because a browser frontend has no local filesystem to reach them with.
*/
export class FilePersistenceElement implements PersistenceElement {
    // Those are not thread safe / re-entrant... each different thread should
    // use its own arrays
    private static readonly byteBuffer1byte = new Uint8Array(1);
    private static readonly byteBuffer2byte = new Uint8Array(2);
    private static readonly byteBuffer4byte = new Uint8Array(4);
    private static readonly byteBuffer8byte = new Uint8Array(8);

    // Long int should use an 8-sized array, not a 4-sized. Check.
    private static readonly bytesForLong = new Uint8Array(4);

    private static signedByte2unsignedInteger(value: number): number {
        return value & 0xff;
    }

    /** The character of the ISO-8859-1 code of a byte. */
    private static latin1Char(value: number): string {
        return globalThis.String.fromCharCode(value & 0xff);
    }

    public static readByteInt(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer1byte);
        return VSDK.unsigned8BitInteger2signedByte(FilePersistenceElement.byteBuffer1byte[0] as number);
    }

    public static readByteUnsignedInt(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer1byte);
        return FilePersistenceElement.signedByte2unsignedInteger(FilePersistenceElement.byteBuffer1byte[0] as number);
    }

    public static writeByte(os: OutputStream, value: number): void {
        FilePersistenceElement.byteBuffer1byte[0] = value;
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.byteBuffer1byte);
    }

    public static writeBool(os: OutputStream, value: boolean): void {
        FilePersistenceElement.writeByte(os, value ? 1 : 0);
    }

    /**
    Given a previously initialized array of bytes, this method fills it
    with information readed from the given input stream.

    `readBytes(is, bytesBuffer)` fills the whole array and throws
    `EOFException` when the stream ends first. `readBytes(is, bytesBuffer,
    length)` fills the first `length` bytes; when the stream ends first, it
    reports the error through `Logger`, fills the rest with zeros and
    returns.
    */
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null): void;
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null, length: number): void;
    public static readBytes(is: InputStream, bytesBuffer: Uint8Array | null, length?: number): void {
        if (length !== undefined) {
            FilePersistenceElement.readBytesUpTo(is, bytesBuffer, length);
            return;
        }
        if (bytesBuffer === null) {
            throw new IllegalArgumentException("bytesBuffer can not be null");
        }

        let offset = 0;
        let numRead = 0;
        const fullLength = bytesBuffer.length;
        do {
            numRead = is.readBytes(bytesBuffer, offset, fullLength - offset);
            if (numRead <= 0) {
                break;
            }
            offset += numRead;
        } while (offset < fullLength && numRead >= 0);

        if (offset < fullLength) {
            throw new EOFException("Could not read requested length (" + offset + "/" + fullLength + ")");
        }
    }

    private static readBytesUpTo(is: InputStream, bytesBuffer: Uint8Array | null, length: number): void {
        if (bytesBuffer === null || length < 0) {
            Logger.reportMessage(null, Logger.ERROR, "FilePersistenceElement::readBytes", "invalid buffer");
            return;
        }

        let offset = 0;
        let numRead = 0;
        do {
            try {
                numRead = is.readBytes(bytesBuffer, offset, length - offset);
            } catch {
                Logger.reportMessage(null, Logger.ERROR, "FilePersistenceElement::readBytes", "read error");
                numRead = -1;
            }
            if (numRead <= 0) {
                break;
            }
            offset += numRead;
        } while (offset < length && numRead >= 0);

        if (offset < length) {
            for (let i = offset; i < length; i++) {
                bytesBuffer[i] = 0;
            }
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "FilePersistenceElement::readBytes",
                "could not read requested length (" + offset + "/" + length + ")",
            );
        }
    }

    /**
    Given a previously initialized array of bytes, this method writes it
    to the given output stream. `writeBytes(os, bytesBuffer, length)` writes
    the first `length` bytes, and reports invalid arguments and write
    failures through `Logger` (use `writeBytesChecked` to know about them).
    */
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array): void;
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array | null, length: number): void;
    public static writeBytes(os: OutputStream, bytesBuffer: Uint8Array | null, length?: number): void {
        if (length === undefined) {
            const buffer = bytesBuffer as Uint8Array;
            os.writeBytes(buffer, 0, buffer.length);
            return;
        }
        if (bytesBuffer === null || length < 0) {
            Logger.reportMessage(null, Logger.ERROR, "FilePersistenceElement::writeBytes", "invalid arguments");
            return;
        }
        if (length === 0) {
            return;
        }
        try {
            os.writeBytes(bytesBuffer, 0, length);
        } catch {
            Logger.reportMessage(null, Logger.ERROR, "FilePersistenceElement::writeBytes", "write error");
        }
    }

    /**
    Receives an signed 16 bits integer (C++ short) and exports its data to a
    signed 8 bit byte array in direct endianess order.

    Pending to check: verify if inNumberToConvert parameter could be used
    of short type.
    */
    private static signedShort2byteArrayDirect(
        outArrayToBeExported: Uint8Array,
        inStartIndexInsideArray: number,
        inNumberToConvert: number,
    ): void {
        let i: number;
        const length = 2;

        // Convert number to array
        for (i = 0; i < length; i++) {
            FilePersistenceElement.byteBuffer2byte[i] = (inNumberToConvert & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = inStartIndexInsideArray, cnt = 0; i < inStartIndexInsideArray + length; i++, cnt++) {
            outArrayToBeExported[i] = FilePersistenceElement.byteBuffer2byte[cnt] as number;
        }
    }

    /**
    Receives an signed 16 bits integer (C++ short) and exports its data to a
    signed 8 bit byte array in reverse endianess order.

    Pending to check: verify if inNumberToConvert parameter could be used
    of short type.
    */
    private static signedShort2byteArrayInvert(
        outArrayToBeExported: Uint8Array,
        inStartIndexInsideArray: number,
        inNumberToConvert: number,
    ): void {
        let i: number;
        const lenght = 2;

        // Convert number to array
        for (i = 0; i < lenght; i++) {
            FilePersistenceElement.byteBuffer2byte[lenght - i - 1] = (inNumberToConvert & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = inStartIndexInsideArray, cnt = 0; i < inStartIndexInsideArray + lenght; i++, cnt++) {
            outArrayToBeExported[i] = FilePersistenceElement.byteBuffer2byte[cnt] as number;
        }
    }

    private static byteArray2signedShortDirect(arr: Uint8Array, start: number): number {
        const low = (arr[start] as number) & 0xff;
        const high = (arr[start + 1] as number) & 0xff;
        return (high << 8) | low;
    }

    private static byteArray2signedShortInvert(arr: Uint8Array, start: number): number {
        const low = (arr[start] as number) & 0xff;
        const high = (arr[start + 1] as number) & 0xff;
        return (low << 8) | high;
    }

    private static byteArray2longDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 0;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt++;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Number(accum);
    }

    private static signedInt2byteArrayDirect(arr: Uint8Array, start: number, num: number): void {
        let i: number;
        const len = 4;
        const tmp = new Uint8Array(len);

        // Convert number to array
        for (i = 0; i < len; i++) {
            tmp[i] = (num & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            arr[i] = tmp[cnt] as number;
        }
    }

    private static signedInt2byteArrayInvert(arr: Uint8Array, start: number, num: number): void {
        let i: number;
        const len = 4;
        const tmp = new Uint8Array(len);

        // Convert number to array
        for (i = 0; i < len; i++) {
            tmp[len - i - 1] = (num & (0xff << (8 * i))) >> (8 * i);
        }

        // Export subarray to end array
        let cnt: number;
        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            arr[i] = tmp[cnt] as number;
        }
    }

    private static byteArray2longInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 3;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Number(accum);
    }

    private static byteArray2floatDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt: number;
        const tmp = new Uint8Array(len);

        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            tmp[cnt] = arr[i] as number;
        }
        let accum = 0;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= ((tmp[i] as number) & 0xff) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static byteArray2doubleDirect(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 8;
        let cnt: number;
        const tmp = new Uint8Array(len);

        for (i = start, cnt = 0; i < start + len; i++, cnt++) {
            tmp[cnt] = arr[i] as number;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 64; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Double.longBitsToDouble(BigInt.asIntN(64, accum));
    }

    private static byteArray2floatInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 4;
        let cnt = 3;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0;
        i = 0;
        for (let shiftBy = 0; shiftBy < 32; shiftBy += 8) {
            accum |= ((tmp[i] as number) & 0xff) << shiftBy;
            i++;
        }
        return Float.intBitsToFloat(accum);
    }

    private static byteArray2doubleInvert(arr: Uint8Array, start: number): number {
        let i: number;
        const len = 8;
        let cnt = 7;
        const tmp = new Uint8Array(len);
        for (i = start; i < start + len; i++) {
            tmp[cnt] = arr[i] as number;
            cnt--;
        }
        let accum = 0n;
        i = 0;
        for (let shiftBy = 0; shiftBy < 64; shiftBy += 8) {
            accum |= BigInt((tmp[i] as number) & 0xff) << BigInt(shiftBy);
            i++;
        }
        return Double.longBitsToDouble(BigInt.asIntN(64, accum));
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return integer representation for given bit stream on big endian order
    */
    public static byteArray2signedShortBE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2signedShortInvert(arr, start);
    }

    public static signedShort2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        FilePersistenceElement.signedShort2byteArrayInvert(arr, start, num);
    }

    public static signedShort2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        FilePersistenceElement.signedShort2byteArrayDirect(arr, start, num);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return integer representation for given bit stream on little endian order
    */
    public static byteArray2signedShortLE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2signedShortDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return long integer representation for given bit stream on big endian order
    */
    public static byteArray2longBE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2longInvert(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return long integer representation for given bit stream on little
    endian order
    */
    public static byteArray2longLE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2longDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return single precision float number representation for given bit stream
    on big endian order
    */
    public static byteArray2floatBE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2floatInvert(arr, start);
    }

    public static float2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        const a = Float.floatToIntBits(num);
        FilePersistenceElement.signedInt2byteArrayInvert(arr, start, a);
    }

    public static float2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        const a = Float.floatToIntBits(num);
        FilePersistenceElement.signedInt2byteArrayDirect(arr, start, a);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return single precision float representation for given bit stream on
    little endian order
    */
    public static byteArray2floatLE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2floatDirect(arr, start);
    }

    /**
    This method is responsible of taking into account the endianess of the
    original data
    @return double precission float representation for given bit stream on
    little endian order
    */
    public static byteArray2doubleLE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2doubleDirect(arr, start);
    }

    /**
    @return double precission float representation for given bit stream on
    bit endian order
    */
    public static byteArray2doubleBE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2doubleInvert(arr, start);
    }

    public static readSignedShortLE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer2byte);
        return FilePersistenceElement.byteArray2signedShortLE(FilePersistenceElement.byteBuffer2byte, 0);
    }

    public static readSignedShortBE(is: InputStream): number {
        const arr = new Uint8Array(2);
        FilePersistenceElement.readBytes(is, arr);
        return FilePersistenceElement.byteArray2signedShortBE(arr, 0);
    }

    public static writeSignedShortBE(os: OutputStream, num: number): void {
        FilePersistenceElement.signedShort2byteArrayBE(FilePersistenceElement.byteBuffer2byte, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.byteBuffer2byte);
    }

    public static writeSignedShortLE(os: OutputStream, num: number): void {
        FilePersistenceElement.signedShort2byteArrayLE(FilePersistenceElement.byteBuffer2byte, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.byteBuffer2byte);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    */
    public static readLongLE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.bytesForLong);
        return FilePersistenceElement.byteArray2longLE(FilePersistenceElement.bytesForLong, 0);
    }

    public static writeInt32LE(os: OutputStream, num: number): void {
        FilePersistenceElement.writeLongLE(os, num);
    }

    public static writeInt64LE(os: OutputStream, num: bigint): void {
        const low = Number(BigInt.asIntN(32, num & 0xffffffffn));
        const high = Number(BigInt.asIntN(32, (BigInt.asUintN(64, num) >> 32n) & 0xffffffffn));
        FilePersistenceElement.writeInt32LE(os, low);
        FilePersistenceElement.writeInt32LE(os, high);
    }

    public static writeDoubleLE(os: OutputStream, num: number): void {
        const bits = Double.doubleToLongBits(num);
        FilePersistenceElement.writeInt64LE(os, bits);
    }

    /**
    Pending to check. Is this really managing 64 bit long integers?
    */
    public static readLongBE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.bytesForLong);
        return FilePersistenceElement.byteArray2longBE(FilePersistenceElement.bytesForLong, 0);
    }

    public static readFloatLE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer4byte);
        return FilePersistenceElement.byteArray2floatLE(FilePersistenceElement.byteBuffer4byte, 0);
    }

    public static readDoubleLE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer8byte);
        return FilePersistenceElement.byteArray2doubleLE(FilePersistenceElement.byteBuffer8byte, 0);
    }

    public static readDoubleBE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer8byte);
        return FilePersistenceElement.byteArray2doubleBE(FilePersistenceElement.byteBuffer8byte, 0);
    }

    public static readFloatBE(is: InputStream): number {
        FilePersistenceElement.readBytes(is, FilePersistenceElement.byteBuffer4byte);
        return FilePersistenceElement.byteArray2floatBE(FilePersistenceElement.byteBuffer4byte, 0);
    }

    public static writeFloatBE(os: OutputStream, num: number): void {
        FilePersistenceElement.float2byteArrayBE(FilePersistenceElement.byteBuffer4byte, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.byteBuffer4byte);
    }

    public static writeFloatLE(os: OutputStream, num: number): void {
        FilePersistenceElement.float2byteArrayLE(FilePersistenceElement.byteBuffer4byte, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.byteBuffer4byte);
    }

    public static writeLongBE(os: OutputStream, num: number): void {
        FilePersistenceElement.signedInt2byteArrayInvert(FilePersistenceElement.bytesForLong, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.bytesForLong);
    }

    public static writeLongLE(os: OutputStream, num: number): void {
        FilePersistenceElement.signedInt2byteArrayDirect(FilePersistenceElement.bytesForLong, 0, num);
        FilePersistenceElement.writeBytes(os, FilePersistenceElement.bytesForLong);
    }

    public static readAsciiFixedSizeString(is: InputStream, size: number): string {
        if (size <= 0) {
            return "";
        }

        // Alternative implementation by Leidy Lozano:
        const bytesForString = new Uint8Array(size);
        FilePersistenceElement.readBytes(is, bytesForString);

        const msg = FilePersistenceElement.decodeUtf8(bytesForString);

        const skip = new Uint8Array(1);
        FilePersistenceElement.readBytes(is, skip);

        return msg;
    }

    /**
    Reads a string ended by a null character, each byte as the character of
    its ISO-8859-1 code.
    @throws EOFException if the stream ends before the null character
    */
    public static readAsciiString(is: InputStream): string {
        let text = "";
        let character = FilePersistenceElement.readTextByte(is);
        while (character !== 0x00) {
            text += FilePersistenceElement.latin1Char(character);
            character = FilePersistenceElement.readTextByte(is);
        }
        return text;
    }

    /**
    Reads a UTF-8 string ended by a null character.
    @throws EOFException if the stream ends before the null character
    */
    public static readUtf8String(is: InputStream): string {
        const text = new ByteArrayOutputStream();
        let character = FilePersistenceElement.readTextByte(is);
        while (character !== 0x00) {
            text.write(character);
            character = FilePersistenceElement.readTextByte(is);
        }
        return FilePersistenceElement.decodeUtf8(text.toByteArray());
    }

    /**
    @param arr the two bytes of a character of the UTF-8 encoding
    @return the character, or null if they are not the encoding of a
    character of two bytes
    */
    public static buildUtf8Char(arr: Uint8Array): string | null {
        const a = FilePersistenceElement.signedByte2unsignedInteger(arr[0] as number);
        const b = FilePersistenceElement.signedByte2unsignedInteger(arr[1] as number);
        if (a >> 5 !== 0x06 || b >> 6 !== 0x02) {
            return null;
        }
        return FilePersistenceElement.decodeUtf8(arr.subarray(0, 2));
    }

    /**
    Reads a line of UTF-8 text, as `readAsciiLine` does.
    @throws EOFException if the stream is at its end
    */
    public static readUtf8Line(is: InputStream): string {
        return FilePersistenceElement.decodeUtf8(FilePersistenceElement.readLineBytes(is));
    }

    /**
    Reads a line: the bytes up to the next '\n', without the '\r's, each byte
    as the character of its ISO-8859-1 code. The last line of the stream may
    lack its '\n'.
    @throws EOFException if the stream is at its end
    */
    public static readAsciiLine(is: InputStream): string {
        let text = "";
        for (const character of FilePersistenceElement.readLineBytes(is)) {
            text += FilePersistenceElement.latin1Char(character);
        }
        return text;
    }

    private static readTextByte(is: InputStream): number {
        const character = is.read();
        if (character < 0) {
            throw new EOFException("The stream ends before the end of the string");
        }
        return character;
    }

    private static readLineBytes(is: InputStream): Uint8Array {
        let character = is.read();
        if (character < 0) {
            throw new EOFException("There is no line to read");
        }
        const line = new ByteArrayOutputStream();
        while (character >= 0 && character !== 0x0a) {
            if (character !== 0x0d) {
                line.write(character);
            }
            character = is.read();
        }
        return line.toByteArray();
    }

    /** Java's `new String(bytes, StandardCharsets.UTF_8)`. */
    private static decodeUtf8(bytes: Uint8Array): string {
        return new TextDecoder("utf-8").decode(bytes);
    }

    private static isInSet(key: number, set: Uint8Array, setLength: number = set.length): boolean {
        for (let i = 0; i < setLength; i++) {
            if (key === set[i]) {
                return true;
            }
        }
        return false;
    }

    /**
    Reads the bytes up to the next separator, each one as the character of
    its ISO-8859-1 code. The separator is read and dropped. With
    `separatorsLength` only the first separators count, and the reading
    stops too at a null character or at the end of the stream; without it,
    the end of the stream throws `EOFException`.
    */
    public static readAsciiToken(is: InputStream, separators: Uint8Array): string;
    public static readAsciiToken(is: InputStream, separators: Uint8Array, separatorsLength: number): string;
    public static readAsciiToken(is: InputStream, separators: Uint8Array, separatorsLength?: number): string {
        const character = new Uint8Array(1);
        let msg = "";

        if (separatorsLength === undefined) {
            do {
                FilePersistenceElement.readBytes(is, character);
                if (!FilePersistenceElement.isInSet(character[0] as number, separators)) {
                    msg = msg + FilePersistenceElement.latin1Char(character[0] as number);
                }
            } while (!FilePersistenceElement.isInSet(character[0] as number, separators));
            return msg;
        }

        do {
            FilePersistenceElement.readBytes(is, character, 1);
            if (character[0] === 0x00) {
                break;
            }
            if (!FilePersistenceElement.isInSet(character[0] as number, separators, separatorsLength)) {
                msg = msg + FilePersistenceElement.latin1Char(character[0] as number);
            }
        } while (!FilePersistenceElement.isInSet(character[0] as number, separators, separatorsLength));

        return msg;
    }

    public static writeAsciiString(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        FilePersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x00;
        FilePersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeUtf8String(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        FilePersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x00;
        FilePersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeAsciiLine(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        FilePersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x0a;
        FilePersistenceElement.writeBytes(writer, end, 1);
    }

    public static writeUtf8Line(writer: OutputStream, cad: string | null): void {
        const text = cad === null ? "" : cad;
        const arr = new TextEncoder().encode(text);
        FilePersistenceElement.writeBytes(writer, arr, arr.length);

        const end = new Uint8Array(1);
        end[0] = 0x0a;
        FilePersistenceElement.writeBytes(writer, end, 1);
    }

    // Checked operations: they return a `PersistenceStatus` and give the value
    // through the last parameter, a one-element array (untouched unless the
    // result is PERSISTENCE_OK). Unlike `readBytes`, a short read is reported,
    // not thrown, logged nor filled with zeros silently.

    public static readBytesChecked(
        is: InputStream,
        bytesBuffer: Uint8Array | null,
        length: number,
        bytesRead: number[] | null = null,
    ): PersistenceStatus {
        if (bytesRead !== null) {
            bytesRead[0] = 0;
        }
        if (bytesBuffer === null || length < 0 || length > bytesBuffer.length) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        if (!isOpen(is)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        let offset = 0;
        let status = attempt(() => {
            while (offset < length) {
                const n = is.readBytes(bytesBuffer, offset, length - offset);
                if (n <= 0) {
                    break;
                }
                offset += n;
            }
        });
        if (status === PersistenceStatus.PERSISTENCE_OK && offset < length) {
            status = PersistenceStatus.PERSISTENCE_END_OF_STREAM;
        }
        if (bytesRead !== null) {
            bytesRead[0] = offset;
        }
        return status;
    }

    /**
    A text line without its end ('\n'); '\r' and NUL bytes are dropped.
    PERSISTENCE_END_OF_STREAM when the stream ends before the first byte, so
    an empty last line is told apart from the end.
    */
    public static readAsciiLineChecked(is: InputStream, line: string[] | null): PersistenceStatus {
        if (line === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        let text = "";
        const character = new Uint8Array(1);
        let anyByte = false;
        while (true) {
            const status = FilePersistenceElement.readBytesChecked(is, character, 1);
            if (status !== PersistenceStatus.PERSISTENCE_OK) {
                if (status === PersistenceStatus.PERSISTENCE_END_OF_STREAM && anyByte) {
                    break;
                }
                return status;
            }
            anyByte = true;
            if (character[0] === 0x0a) {
                break;
            }
            if (character[0] !== 0x0d && character[0] !== 0x00) {
                text += FilePersistenceElement.latin1Char(character[0] as number);
            }
        }
        line[0] = text;
        return PersistenceStatus.PERSISTENCE_OK;
    }

    public static writeBytesChecked(
        os: OutputStream,
        bytesBuffer: Uint8Array | null,
        length: number,
    ): PersistenceStatus {
        if (bytesBuffer === null || length < 0 || length > bytesBuffer.length) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.writeBytes(bytesBuffer, 0, length));
    }

    // Flush and close an output stream, giving a failure (`IOException`)
    // as PERSISTENCE_IO_ERROR.

    public static flushChecked(os: OutputStream): PersistenceStatus {
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.flush());
    }

    public static closeChecked(os: OutputStream): PersistenceStatus {
        if (!isOpen(os)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => os.close());
    }

    public static readInt8(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(1);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 1);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2signedByte(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt8(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(1);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 1);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2unsignedByte(arr, 0);
        }
        return status;
    }

    public static readInt16LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = (FilePersistenceElement.byteArray2unsignedShortLE(arr, 0) << 16) >> 16;
        }
        return status;
    }

    public static readInt16BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = (FilePersistenceElement.byteArray2unsignedShortBE(arr, 0) << 16) >> 16;
        }
        return status;
    }

    public static readUnsignedInt16LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2unsignedShortLE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt16BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(2);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 2);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2unsignedShortBE(arr, 0);
        }
        return status;
    }

    public static readInt32LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2signedIntLE(arr, 0);
        }
        return status;
    }

    public static readInt32BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2signedIntBE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt32LE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2unsignedIntLE(arr, 0);
        }
        return status;
    }

    public static readUnsignedInt32BE(is: InputStream, value: number[] | null): PersistenceStatus {
        const arr = new Uint8Array(4);
        if (value === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const status = FilePersistenceElement.readBytesChecked(is, arr, 4);
        if (status === PersistenceStatus.PERSISTENCE_OK) {
            value[0] = FilePersistenceElement.byteArray2unsignedIntBE(arr, 0);
        }
        return status;
    }

    // Positioning, on the streams that support it: `FileInputStream` and
    // `FileOutputStream` (through their `FileChannel`), `ByteArrayInputStream`
    // and `ByteArrayOutputStream` (`tellOutput` only). Other streams give
    // PERSISTENCE_NOT_SEEKABLE. `skipBytes` stops at the end of the data:
    // skipping past it gives PERSISTENCE_END_OF_STREAM.
    //
    // The protected fields `pos` and `count` that `java.io` gives to the
    // subclasses of `ByteArrayInputStream` are read with index access.

    public static seek(is: InputStream, position: number): PersistenceStatus {
        if (position < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void channel.position(position));
        }
        if (is instanceof ByteArrayInputStream) {
            if (position > is["count"]) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            is["pos"] = position;
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static tell(is: InputStream, position: number[] | null): PersistenceStatus {
        if (position === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (position[0] = channel.position()));
        }
        if (is instanceof ByteArrayInputStream) {
            position[0] = is["pos"];
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static skipBytes(is: InputStream, count: number): PersistenceStatus {
        if (count < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const here = [0];
        const total = [0];
        if (
            FilePersistenceElement.tell(is, here) === PersistenceStatus.PERSISTENCE_OK &&
            FilePersistenceElement.streamLength(is, total) === PersistenceStatus.PERSISTENCE_OK
        ) {
            // A seekable stream: stop at the end of the data
            const wanted = here[0]! + count;
            const target = wanted > total[0]! ? total[0]! : wanted;
            const status = FilePersistenceElement.seek(is, target);
            if (status !== PersistenceStatus.PERSISTENCE_OK) {
                return status;
            }
            return target < wanted ? PersistenceStatus.PERSISTENCE_END_OF_STREAM : PersistenceStatus.PERSISTENCE_OK;
        }
        if (!isOpen(is)) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        let skipped = 0;
        const status = attempt(() => {
            while (skipped < count) {
                const n = is.skip(count - skipped);
                if (n <= 0) {
                    break;
                }
                skipped += n;
            }
        });
        if (status !== PersistenceStatus.PERSISTENCE_OK) {
            return status;
        }
        return skipped < count ? PersistenceStatus.PERSISTENCE_END_OF_STREAM : PersistenceStatus.PERSISTENCE_OK;
    }

    /**
    The C++ `length`, renamed: the own `length` property that every
    JavaScript class has (its number of constructor parameters) hides an
    inherited static method of that name in the subclasses.
    */
    public static streamLength(is: InputStream, length: number[] | null): PersistenceStatus {
        if (length === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(is);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (length[0] = channel.size()));
        }
        if (is instanceof ByteArrayInputStream) {
            length[0] = is["count"];
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    public static seekOutput(os: OutputStream, position: number): PersistenceStatus {
        if (position < 0) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(os);
        if (channel === null) {
            return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
        }
        if (!channel.isOpen()) {
            return PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        return attempt(() => void channel.position(position));
    }

    public static tellOutput(os: OutputStream, position: number[] | null): PersistenceStatus {
        if (position === null) {
            return PersistenceStatus.PERSISTENCE_INVALID_ARGUMENT;
        }
        const channel = channelOf(os);
        if (channel !== null) {
            if (!channel.isOpen()) {
                return PersistenceStatus.PERSISTENCE_IO_ERROR;
            }
            return attempt(() => void (position[0] = channel.position()));
        }
        if (os instanceof ByteArrayOutputStream) {
            position[0] = os.size();
            return PersistenceStatus.PERSISTENCE_OK;
        }
        return PersistenceStatus.PERSISTENCE_NOT_SEEKABLE;
    }

    // Byte arrays: the cases missing above, independent of the byte order of
    // the machine.

    public static byteArray2signedByte(arr: Uint8Array, start: number): number {
        return ((arr[start] as number) << 24) >> 24;
    }

    public static byteArray2unsignedByte(arr: Uint8Array, start: number): number {
        return arr[start] as number;
    }

    public static byteArray2unsignedShortLE(arr: Uint8Array, start: number): number {
        return (arr[start] as number) | ((arr[start + 1] as number) << 8);
    }

    public static byteArray2unsignedShortBE(arr: Uint8Array, start: number): number {
        return ((arr[start] as number) << 8) | (arr[start + 1] as number);
    }

    public static byteArray2signedIntLE(arr: Uint8Array, start: number): number {
        return (
            (arr[start] as number) |
            ((arr[start + 1] as number) << 8) |
            ((arr[start + 2] as number) << 16) |
            ((arr[start + 3] as number) << 24)
        );
    }

    public static byteArray2signedIntBE(arr: Uint8Array, start: number): number {
        return (
            ((arr[start] as number) << 24) |
            ((arr[start + 1] as number) << 16) |
            ((arr[start + 2] as number) << 8) |
            (arr[start + 3] as number)
        );
    }

    public static byteArray2unsignedIntLE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2signedIntLE(arr, start) >>> 0;
    }

    public static byteArray2unsignedIntBE(arr: Uint8Array, start: number): number {
        return FilePersistenceElement.byteArray2signedIntBE(arr, start) >>> 0;
    }

    public static signedInt2byteArrayLE(arr: Uint8Array, start: number, num: number): void {
        arr[start] = num & 0xff;
        arr[start + 1] = (num >> 8) & 0xff;
        arr[start + 2] = (num >> 16) & 0xff;
        arr[start + 3] = (num >> 24) & 0xff;
    }

    public static signedInt2byteArrayBE(arr: Uint8Array, start: number, num: number): void {
        arr[start] = (num >> 24) & 0xff;
        arr[start + 1] = (num >> 16) & 0xff;
        arr[start + 2] = (num >> 8) & 0xff;
        arr[start + 3] = num & 0xff;
    }

    public static writeUnsignedShortLE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(2);
        arr[0] = num & 0xff;
        arr[1] = (num >> 8) & 0xff;
        FilePersistenceElement.writeBytes(os, arr, 2);
    }

    public static writeUnsignedShortBE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(2);
        arr[0] = (num >> 8) & 0xff;
        arr[1] = num & 0xff;
        FilePersistenceElement.writeBytes(os, arr, 2);
    }

    public static writeInt32BE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        FilePersistenceElement.signedInt2byteArrayBE(arr, 0, num);
        FilePersistenceElement.writeBytes(os, arr, 4);
    }

    public static writeUnsignedInt32LE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        FilePersistenceElement.signedInt2byteArrayLE(arr, 0, num);
        FilePersistenceElement.writeBytes(os, arr, 4);
    }

    public static writeUnsignedInt32BE(os: OutputStream, num: number): void {
        const arr = new Uint8Array(4);
        FilePersistenceElement.signedInt2byteArrayBE(arr, 0, num);
        FilePersistenceElement.writeBytes(os, arr, 4);
    }
    // Instance channel

    private channelInput: InputStream | null = null;
    private channelOutput: OutputStream | null = null;
    private channelPosition = 0;
    private channelInputView: InputStream | null = null;
    private channelOutputView: OutputStream | null = null;
    private readonly channelScalar = new Uint8Array(8);
    private readonly channelScalarView = new DataView(this.channelScalar.buffer);

    /**
    Reads a stream, writes a stream, or reads a memory buffer; closing the
    element closes the stream. Without a source, for the persistence classes
    that extend this class to use its static methods, the instance can not
    read or write.
    */
    public constructor(source: InputStream | OutputStream | Uint8Array | null = null) {
        if (source instanceof Uint8Array) {
            this.channelInput = new ByteArrayInputStream(source);
        } else if (source instanceof InputStream) {
            this.channelInput = source;
            const here = [0];
            if (FilePersistenceElement.tell(source, here) === PersistenceStatus.PERSISTENCE_OK) {
                this.channelPosition = here[0]!;
            }
        } else if (source instanceof OutputStream) {
            this.channelOutput = source;
            const here = [0];
            if (FilePersistenceElement.tellOutput(source, here) === PersistenceStatus.PERSISTENCE_OK) {
                this.channelPosition = here[0]!;
            }
        }
    }

    /** Reads a memory buffer, with random access. */
    public static ofBytes(data: Uint8Array): FilePersistenceElement {
        return new FilePersistenceElement(data);
    }

    public isSeekable(): boolean {
        const here = [0];
        if (this.channelInput !== null) {
            return FilePersistenceElement.streamLength(this.channelInput, here) === PersistenceStatus.PERSISTENCE_OK;
        }
        if (this.channelOutput !== null) {
            return channelOf(this.channelOutput) !== null;
        }
        return false;
    }

    public position(): number {
        return this.channelPosition;
    }

    public seek(position: number): void {
        if (position < 0) {
            throw new IOException("Negative position " + String(position));
        }
        let status: PersistenceStatus;
        if (this.channelInput !== null) {
            const total = this.length();
            if (total >= 0 && position > total) {
                throw new EOFException(
                    "Position " + String(position) + " is after the end of the data (" + String(total) + ")",
                );
            }
            status = FilePersistenceElement.seek(this.channelInput, position);
        } else if (this.channelOutput !== null) {
            status = FilePersistenceElement.seekOutput(this.channelOutput, position);
        } else {
            status = PersistenceStatus.PERSISTENCE_IO_ERROR;
        }
        FilePersistenceElement.requireOk(status, "seek");
        this.channelPosition = position;
    }

    public skip(count: number): void {
        if (count < 0) {
            throw new IOException("Negative count " + String(count));
        }
        const total = this.length();
        if (this.isSeekable() && total >= 0) {
            if (this.channelPosition + count > total) {
                this.seek(total);
                throw new EOFException("The data end before skipping " + String(count) + " bytes");
            }
            this.seek(this.channelPosition + count);
            return;
        }
        const input = this.requireInput();
        let skipped = 0;
        while (skipped < count) {
            let n = input.skip(count - skipped);
            if (n <= 0) {
                if (input.read() < 0) {
                    break;
                }
                n = 1;
            }
            skipped += n;
        }
        this.channelPosition += skipped;
        if (skipped < count) {
            throw new EOFException("The data end before skipping " + String(count) + " bytes");
        }
    }

    public length(): number {
        const total = [0];
        if (this.channelInput !== null) {
            return FilePersistenceElement.streamLength(this.channelInput, total) === PersistenceStatus.PERSISTENCE_OK
                ? total[0]!
                : -1;
        }
        const channel = this.channelOutput === null ? null : channelOf(this.channelOutput);
        return channel === null ? -1 : channel.size();
    }

    private static requireOk(status: PersistenceStatus, operation: string): void {
        if (status === PersistenceStatus.PERSISTENCE_NOT_SEEKABLE) {
            throw new IOException("The stream can not " + operation);
        }
        if (status !== PersistenceStatus.PERSISTENCE_OK) {
            throw new IOException("Could not " + operation + " (" + PersistenceStatus[status] + ")");
        }
    }

    private requireInput(): InputStream {
        if (this.channelInput === null) {
            throw new IOException("The element is not open for reading");
        }
        return this.channelInput;
    }

    private requireOutput(): OutputStream {
        if (this.channelOutput === null) {
            throw new IOException("The element is not open for writing");
        }
        return this.channelOutput;
    }

    private readFully(buffer: Uint8Array, offset: number, length: number): void {
        InputStream.requireRange(buffer, offset, length);
        const target = offset === 0 ? buffer : buffer.subarray(offset);
        const done = [0];
        const status = FilePersistenceElement.readBytesChecked(this.requireInput(), target, length, done);
        this.channelPosition += done[0]!;
        if (status === PersistenceStatus.PERSISTENCE_END_OF_STREAM) {
            throw new EOFException("Could not read requested length (" + String(done[0]) + "/" + String(length) + ")");
        }
        FilePersistenceElement.requireOk(status, "read");
    }

    private readByteOrEnd(): number {
        const value = this.requireInput().read();
        if (value >= 0) {
            this.channelPosition++;
        }
        return value;
    }

    private writeFully(buffer: Uint8Array, offset: number, length: number): void {
        OutputStream.requireRange(buffer, offset, length);
        const status = FilePersistenceElement.writeBytesChecked(
            this.requireOutput(),
            offset === 0 ? buffer : buffer.subarray(offset),
            length,
        );
        FilePersistenceElement.requireOk(status, "write");
        this.channelPosition += length;
    }

    private readScalar(size: number): DataView {
        this.readFully(this.channelScalar, 0, size);
        return this.channelScalarView;
    }

    private writeScalar(size: number): void {
        this.writeFully(this.channelScalar, 0, size);
    }

    /** The data of this element as an `InputStream`, for the static helpers. */
    private asInputStream(): InputStream {
        if (this.channelInputView === null) {
            const owner = this;
            this.channelInputView = new (class extends InputStream {
                public override read(): number {
                    return owner.readByteOrEnd();
                }
            })();
        }
        return this.channelInputView;
    }

    /** This element as an `OutputStream`, for the static helpers. */
    private asOutputStream(): OutputStream {
        if (this.channelOutputView === null) {
            const owner = this;
            this.channelOutputView = new (class extends OutputStream {
                public override write(value: number): void {
                    owner.channelScalar[0] = value & 0xff;
                    owner.writeScalar(1);
                }

                public override writeBytes(buffer: Uint8Array, offset = 0, length = buffer.length - offset): void {
                    owner.writeFully(buffer, offset, length);
                }
            })();
        }
        return this.channelOutputView;
    }

    public readInt8(): number {
        return this.readScalar(1).getInt8(0);
    }

    public readUInt8(): number {
        return this.readScalar(1).getUint8(0);
    }

    public readInt16LE(): number {
        return this.readScalar(2).getInt16(0, true);
    }

    public readInt16BE(): number {
        return this.readScalar(2).getInt16(0, false);
    }

    public readUInt16LE(): number {
        return this.readScalar(2).getUint16(0, true);
    }

    public readUInt16BE(): number {
        return this.readScalar(2).getUint16(0, false);
    }

    public readInt32LE(): number {
        return this.readScalar(4).getInt32(0, true);
    }

    public readInt32BE(): number {
        return this.readScalar(4).getInt32(0, false);
    }

    public readUInt32LE(): number {
        return this.readScalar(4).getUint32(0, true);
    }

    public readUInt32BE(): number {
        return this.readScalar(4).getUint32(0, false);
    }

    public readInt64LE(): bigint {
        return this.readScalar(8).getBigInt64(0, true);
    }

    public readInt64BE(): bigint {
        return this.readScalar(8).getBigInt64(0, false);
    }

    public readFloat32LE(): number {
        return this.readScalar(4).getFloat32(0, true);
    }

    public readFloat32BE(): number {
        return this.readScalar(4).getFloat32(0, false);
    }

    public readFloat64LE(): number {
        return this.readScalar(8).getFloat64(0, true);
    }

    public readFloat64BE(): number {
        return this.readScalar(8).getFloat64(0, false);
    }

    public readBoolean(): boolean {
        return this.readUInt8() !== 0;
    }

    public readBytes(buffer: Uint8Array, offset: number, length: number): void {
        this.readFully(buffer, offset, length);
    }

    public readFixedSizeAsciiString(size: number): string {
        if (size <= 0) {
            return "";
        }
        const text = new Uint8Array(size);
        this.readFully(text, 0, size);
        let result = "";
        for (let i = 0; i < size && text[i] !== 0x00; i++) {
            result += String.fromCharCode(text[i]!);
        }
        return result;
    }

    public readAsciiString(): string {
        return FilePersistenceElement.readAsciiString(this.asInputStream());
    }

    public readUtf8String(): string {
        return FilePersistenceElement.readUtf8String(this.asInputStream());
    }

    public readAsciiLine(): string {
        return FilePersistenceElement.readAsciiLine(this.asInputStream());
    }

    public readUtf8Line(): string {
        return FilePersistenceElement.readUtf8Line(this.asInputStream());
    }

    public readAsciiToken(separators: Uint8Array): string {
        return FilePersistenceElement.readAsciiToken(this.asInputStream(), separators);
    }

    public writeInt8(value: number): void {
        this.channelScalarView.setInt8(0, (value << 24) >> 24);
        this.writeScalar(1);
    }

    public writeInt16LE(value: number): void {
        this.channelScalarView.setInt16(0, (value << 16) >> 16, true);
        this.writeScalar(2);
    }

    public writeInt16BE(value: number): void {
        this.channelScalarView.setInt16(0, (value << 16) >> 16, false);
        this.writeScalar(2);
    }

    public writeInt32LE(value: number): void {
        this.channelScalarView.setInt32(0, value | 0, true);
        this.writeScalar(4);
    }

    public writeInt32BE(value: number): void {
        this.channelScalarView.setInt32(0, value | 0, false);
        this.writeScalar(4);
    }

    public writeInt64LE(value: bigint): void {
        this.channelScalarView.setBigInt64(0, BigInt.asIntN(64, value), true);
        this.writeScalar(8);
    }

    public writeInt64BE(value: bigint): void {
        this.channelScalarView.setBigInt64(0, BigInt.asIntN(64, value), false);
        this.writeScalar(8);
    }

    public writeFloat32LE(value: number): void {
        this.channelScalarView.setFloat32(0, value, true);
        this.writeScalar(4);
    }

    public writeFloat32BE(value: number): void {
        this.channelScalarView.setFloat32(0, value, false);
        this.writeScalar(4);
    }

    public writeFloat64LE(value: number): void {
        this.channelScalarView.setFloat64(0, value, true);
        this.writeScalar(8);
    }

    public writeFloat64BE(value: number): void {
        this.channelScalarView.setFloat64(0, value, false);
        this.writeScalar(8);
    }

    public writeBoolean(value: boolean): void {
        this.channelScalar[0] = value ? 1 : 0;
        this.writeScalar(1);
    }

    public writeBytes(buffer: Uint8Array, offset: number, length: number): void {
        this.writeFully(buffer, offset, length);
    }

    public writeAsciiString(text: string | null): void {
        FilePersistenceElement.writeAsciiString(this.asOutputStream(), text);
    }

    public writeUtf8String(text: string | null): void {
        FilePersistenceElement.writeUtf8String(this.asOutputStream(), text);
    }

    public writeAsciiLine(text: string | null): void {
        FilePersistenceElement.writeAsciiLine(this.asOutputStream(), text);
    }

    public writeUtf8Line(text: string | null): void {
        FilePersistenceElement.writeUtf8Line(this.asOutputStream(), text);
    }

    public flush(): void {
        this.channelOutput?.flush();
    }

    public startLabel(_type: PersistenceLabelType, _name: string): PersistenceLabel {
        return PersistenceLabel.NONE;
    }

    public endLabel(_label: PersistenceLabel): void {}

    public close(): void {
        try {
            this.channelInput?.close();
            this.channelOutput?.close();
        } finally {
            this.channelInput = null;
            this.channelOutput = null;
        }
    }
}
