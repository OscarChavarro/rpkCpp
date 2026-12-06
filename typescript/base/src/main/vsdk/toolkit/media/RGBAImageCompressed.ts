import { CLONEABLE, type Cloneable } from "../../../java/lang/Cloneable.js";
import { Entity } from "../common/Entity.js";
import { VSDK } from "../common/VSDK.js";
import { Logger } from "../common/logging/Logger.js";
import { Image } from "./Image.js";
import { RGBPixel } from "./RGBPixel.js";
import { RGBAPixel } from "./RGBAPixel.js";

/**
Compressed RGBA image blocks (DXT1, DXT3, DXT5), kept as they are read so a
renderer can upload them without decompressing.

Java keeps the blocks twice: as a `byte[]` and as a direct `ByteBuffer` copy.
Here the direct copy is a `Uint8Array`. Java's `getRawImageDirectBuffer()`
fails with a `NullPointerException` after `dettach()`; this one returns null,
which the WebGL renderer checks.
*/
export class RGBAImageCompressed extends Image implements Cloneable {
    // Java `implements Cloneable`, as a run-time marker
    public static readonly [CLONEABLE] = true;

    public static readonly COMPRESSION_UNKNOWN = 0;
    public static readonly COMPRESSION_DXT1 = 1;
    public static readonly COMPRESSION_DXT3 = 3;
    public static readonly COMPRESSION_DXT5 = 5;

    private data: Int8Array | null;
    private directData: Uint8Array | null;
    private xSize: number;
    private ySize: number;
    private compressionFormat: number;
    private compressedDataSize: number;

    public constructor() {
        super();
        this.data = null;
        this.directData = null;
        this.xSize = 0;
        this.ySize = 0;
        this.compressionFormat = RGBAImageCompressed.COMPRESSION_UNKNOWN;
        this.compressedDataSize = 0;
    }

    public dettach(): void {
        this.data = null;
        this.directData = null;
    }

    public override getSizeInBytes(): number {
        const dataSize: number = this.data === null ? 0 : this.data.length;
        return dataSize + 4 * Entity.INT_SIZE_IN_BYTES + Entity.POINTER_SIZE_IN_BYTES;
    }

    public init(width: number, height: number): boolean {
        this.xSize = width;
        this.ySize = height;
        this.compressionFormat = RGBAImageCompressed.COMPRESSION_UNKNOWN;
        this.compressedDataSize = 0;
        this.data = new Int8Array(0);
        this.directData = new Uint8Array(0);
        return true;
    }

    public initNoFill(width: number, height: number): boolean {
        return this.init(width, height);
    }

    public initCompressed(
        width: number,
        height: number,
        compressionFormat: number,
        compressedData: Int8Array | Uint8Array | null,
    ): boolean {
        if (width <= 0 || height <= 0 || compressedData === null) {
            this.data = null;
            this.directData = null;
            this.xSize = 0;
            this.ySize = 0;
            this.compressionFormat = RGBAImageCompressed.COMPRESSION_UNKNOWN;
            this.compressedDataSize = 0;
            return false;
        }
        this.xSize = width;
        this.ySize = height;
        this.compressionFormat = compressionFormat;
        this.compressedDataSize = RGBAImageCompressed.calculateTopLevelDataSize(width, height, compressionFormat);
        if (compressedData.length < this.compressedDataSize) {
            this.data = null;
            this.directData = null;
            this.xSize = 0;
            this.ySize = 0;
            this.compressionFormat = RGBAImageCompressed.COMPRESSION_UNKNOWN;
            this.compressedDataSize = 0;
            return false;
        }
        // Arrays.copyOf, then the direct buffer copy
        this.data = Int8Array.from(compressedData, (v: number): number => (v << 24) >> 24);
        this.directData = new Uint8Array(this.data.buffer.slice(0));
        return true;
    }

    public setRawImage(
        width: number,
        height: number,
        compressionFormat: number,
        compressedData: Int8Array | Uint8Array | null,
    ): void {
        this.initCompressed(width, height, compressionFormat, compressedData);
    }

    public getCompressionFormat(): number {
        return this.compressionFormat;
    }

    public getCompressedDataSize(): number {
        return this.compressedDataSize;
    }

    public getRawImage(): Int8Array | null {
        return this.data;
    }

    public getRawImageDirectBuffer(): Uint8Array | null {
        return this.directData;
    }

    public getXSize(): number {
        return this.xSize;
    }

    public getYSize(): number {
        return this.ySize;
    }

    public putPixel(x: number, y: number, r: number, g: number, b: number): void;
    public putPixel(x: number, y: number, r: number, g: number, b: number, a: number): void;
    public putPixel(x: number, y: number, p: RGBAPixel): void;
    public putPixel(_x: number, _y: number, _r: number | RGBAPixel, _g?: number, _b?: number, _a?: number): void {
        this.reportUnsupportedPixelAccess("putPixel");
    }

    public putPixelRgb(_x: number, _y: number, _p: RGBPixel): void {
        this.reportUnsupportedPixelAccess("putPixelRgb");
    }

    public getPixel(_x: number, _y: number): RGBAPixel {
        this.reportUnsupportedPixelAccess("getPixel");
        return new RGBAPixel();
    }

    public getPixelRgb(x: number, y: number): RGBPixel;
    public getPixelRgb(x: number, y: number, p: RGBPixel): void;
    public getPixelRgb(_x: number, _y: number, p?: RGBPixel): RGBPixel | void {
        this.reportUnsupportedPixelAccess("getPixelRgb");
        if (p === undefined) return new RGBPixel();
    }

    public getPixelRgba(_x: number, _y: number, _p: RGBAPixel): void {
        this.reportUnsupportedPixelAccess("getPixelRgba");
    }

    public override clone(): RGBAImageCompressed {
        const copy: RGBAImageCompressed = new RGBAImageCompressed();
        copy.initCompressed(this.xSize, this.ySize, this.compressionFormat, this.data);
        return copy;
    }

    public static calculateTopLevelDataSize(width: number, height: number, compressionFormat: number): number {
        let blockSize: number;

        if (compressionFormat === RGBAImageCompressed.COMPRESSION_DXT1) {
            blockSize = 8;
        } else if (
            compressionFormat === RGBAImageCompressed.COMPRESSION_DXT3 ||
            compressionFormat === RGBAImageCompressed.COMPRESSION_DXT5
        ) {
            blockSize = 16;
        } else {
            return 0;
        }

        const blockWidth: number = Math.max(1, Math.trunc(((width + 3) | 0) / 4));
        const blockHeight: number = Math.max(1, Math.trunc(((height + 3) | 0) / 4));
        return Math.imul(Math.imul(blockWidth, blockHeight), blockSize);
    }

    /**
    Decodes the DXT1, DXT3 or DXT5 data (i.e. for renderers without S3TC
    texture support).
    @return r, g, b, a bytes of each pixel, row by row from the first row of
    the data (as uploaded to a texture), or null if the format is not one of
    them
    */
    public decompressToRgba(): Int8Array | null {
        const fmt: number = this.compressionFormat;
        if (this.data === null) {
            return null;
        }
        if (
            fmt !== RGBAImageCompressed.COMPRESSION_DXT1 &&
            fmt !== RGBAImageCompressed.COMPRESSION_DXT3 &&
            fmt !== RGBAImageCompressed.COMPRESSION_DXT5
        ) {
            Logger.reportMessage(null, VSDK.ERROR, "decompressToRgba", "Cannot decompress format: " + fmt);
            return null;
        }

        const width: number = this.xSize;
        const height: number = this.ySize;
        const src: Int8Array = this.data;
        const rgba: Int8Array = new Int8Array(width * height * 4);

        const blockSize: number = fmt === RGBAImageCompressed.COMPRESSION_DXT1 ? 8 : 16;
        const blockCountX: number = Math.max(1, Math.trunc((width + 3) / 4));
        const blockCountY: number = Math.max(1, Math.trunc((height + 3) / 4));
        let srcOffset: number = 0;

        for (let by: number = 0; by < blockCountY; by++) {
            for (let bx: number = 0; bx < blockCountX; bx++) {
                const alphaOffset: number = srcOffset;
                const colorOffset: number = fmt === RGBAImageCompressed.COMPRESSION_DXT1 ? srcOffset : srcOffset + 8;

                // Decode the 4x4 colour block (DXT1 core)
                const c0: number = RGBAImageCompressed.readUShort(src, colorOffset);
                const c1: number = RGBAImageCompressed.readUShort(src, colorOffset + 2);
                const lookup: number = RGBAImageCompressed.readInt(src, colorOffset + 4);

                const cr: Int32Array = new Int32Array(4);
                const cg: Int32Array = new Int32Array(4);
                const cb: Int32Array = new Int32Array(4);
                const ca: Int32Array = new Int32Array(4);
                RGBAImageCompressed.decodeRgb565(c0, cr, cg, cb, 0);
                RGBAImageCompressed.decodeRgb565(c1, cr, cg, cb, 1);
                ca[0] = 255;
                ca[1] = 255;
                ca[2] = 255;
                ca[3] = 255;

                if (fmt === RGBAImageCompressed.COMPRESSION_DXT1) {
                    if (c0 > c1) {
                        cr[2] = Math.trunc((2 * cr[0]! + cr[1]!) / 3);
                        cg[2] = Math.trunc((2 * cg[0]! + cg[1]!) / 3);
                        cb[2] = Math.trunc((2 * cb[0]! + cb[1]!) / 3);
                        cr[3] = Math.trunc((cr[0]! + 2 * cr[1]!) / 3);
                        cg[3] = Math.trunc((cg[0]! + 2 * cg[1]!) / 3);
                        cb[3] = Math.trunc((cb[0]! + 2 * cb[1]!) / 3);
                    } else {
                        cr[2] = Math.trunc((cr[0]! + cr[1]!) / 2);
                        cg[2] = Math.trunc((cg[0]! + cg[1]!) / 2);
                        cb[2] = Math.trunc((cb[0]! + cb[1]!) / 2);
                        cr[3] = 0;
                        cg[3] = 0;
                        cb[3] = 0;
                        ca[3] = 0;
                    }
                } else {
                    cr[2] = Math.trunc((2 * cr[0]! + cr[1]!) / 3);
                    cg[2] = Math.trunc((2 * cg[0]! + cg[1]!) / 3);
                    cb[2] = Math.trunc((2 * cb[0]! + cb[1]!) / 3);
                    cr[3] = Math.trunc((cr[0]! + 2 * cr[1]!) / 3);
                    cg[3] = Math.trunc((cg[0]! + 2 * cg[1]!) / 3);
                    cb[3] = Math.trunc((cb[0]! + 2 * cb[1]!) / 3);
                }

                for (let py: number = 0; py < 4; py++) {
                    for (let px: number = 0; px < 4; px++) {
                        const pixX: number = bx * 4 + px;
                        const pixY: number = by * 4 + py;
                        if (pixX >= width || pixY >= height) {
                            continue;
                        }
                        const idx: number = (lookup >> (2 * (py * 4 + px))) & 0x3;
                        const dstBase: number = (pixY * width + pixX) * 4;

                        // Int8Array stores wrap as Java's (byte) casts do
                        rgba[dstBase + 0] = cr[idx]!;
                        rgba[dstBase + 1] = cg[idx]!;
                        rgba[dstBase + 2] = cb[idx]!;

                        if (fmt === RGBAImageCompressed.COMPRESSION_DXT1) {
                            rgba[dstBase + 3] = ca[idx]!;
                        } else if (fmt === RGBAImageCompressed.COMPRESSION_DXT3) {
                            // 4-bit alpha per pixel packed in first 8 bytes
                            const alphaShift: number = (py * 4 + px) * 4;
                            const alphaVal: number =
                                (src[alphaOffset + Math.trunc(alphaShift / 8)]! >> (alphaShift % 8)) & 0xf;
                            rgba[dstBase + 3] = (alphaVal << 4) | alphaVal;
                        } else {
                            // DXT5: interpolated alpha
                            const a0: number = src[alphaOffset]! & 0xff;
                            const a1: number = src[alphaOffset + 1]! & 0xff;
                            const aTable: Int32Array = RGBAImageCompressed.buildAlphaTable(a0, a1);
                            const alphaBits: bigint = RGBAImageCompressed.readAlphaBits(src, alphaOffset + 2);
                            const aIdx: number = Number((alphaBits >> BigInt(3 * (py * 4 + px))) & 0x7n);
                            rgba[dstBase + 3] = aTable[aIdx]!;
                        }
                    }
                }

                srcOffset += blockSize;
            }
        }

        return rgba;
    }

    private static readUShort(data: Int8Array, offset: number): number {
        return (data[offset]! & 0xff) | ((data[offset + 1]! & 0xff) << 8);
    }

    private static readInt(data: Int8Array, offset: number): number {
        return (
            (data[offset]! & 0xff) |
            ((data[offset + 1]! & 0xff) << 8) |
            ((data[offset + 2]! & 0xff) << 16) |
            ((data[offset + 3]! & 0xff) << 24)
        );
    }

    /// Java's 48 bit `long`, as a `BigInt` (bitwise operators on numbers keep 32 bits)
    private static readAlphaBits(data: Int8Array, offset: number): bigint {
        let v: bigint = 0n;
        for (let i: number = 0; i < 6; i++) {
            v |= BigInt(data[offset + i]! & 0xff) << BigInt(8 * i);
        }
        return v;
    }

    private static decodeRgb565(packed: number, r: Int32Array, g: Int32Array, b: Int32Array, idx: number): void {
        r[idx] = Math.trunc((((packed >> 11) & 0x1f) * 255) / 31);
        g[idx] = Math.trunc((((packed >> 5) & 0x3f) * 255) / 63);
        b[idx] = Math.trunc(((packed & 0x1f) * 255) / 31);
    }

    private static buildAlphaTable(a0: number, a1: number): Int32Array {
        const t: Int32Array = new Int32Array(8);
        t[0] = a0;
        t[1] = a1;
        if (a0 > a1) {
            t[2] = Math.trunc((6 * a0 + 1 * a1) / 7);
            t[3] = Math.trunc((5 * a0 + 2 * a1) / 7);
            t[4] = Math.trunc((4 * a0 + 3 * a1) / 7);
            t[5] = Math.trunc((3 * a0 + 4 * a1) / 7);
            t[6] = Math.trunc((2 * a0 + 5 * a1) / 7);
            t[7] = Math.trunc((1 * a0 + 6 * a1) / 7);
        } else {
            t[2] = Math.trunc((4 * a0 + 1 * a1) / 5);
            t[3] = Math.trunc((3 * a0 + 2 * a1) / 5);
            t[4] = Math.trunc((2 * a0 + 3 * a1) / 5);
            t[5] = Math.trunc((1 * a0 + 4 * a1) / 5);
            t[6] = 0;
            t[7] = 255;
        }
        return t;
    }

    private reportUnsupportedPixelAccess(method: string): void {
        Logger.reportMessage(
            this,
            VSDK.FATAL_ERROR,
            method,
            "Pixel access is not implemented for RGBAImageCompressed.",
        );
    }
}
