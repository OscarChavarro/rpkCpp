import type { ArrayAllocator } from "../common/memoryManagement/ArrayAllocator.js";
import { Image } from "./Image.js";
import { RGBColorPalette } from "./RGBColorPalette.js";
import { RGBPixel } from "./RGBPixel.js";
import { RGBAImageUncompressed } from "./RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import { byte, checkArrayIndex, javaIntCast, unsigned } from "./_pixel.js";
import { VSDK } from "../common/VSDK.js";
export class IndexedColorImageUncompressed extends Image {
    private data: Int8Array | null = null;
    private xSize = 0;
    private ySize = 0;
    private colorTable: RGBColorPalette;
    public constructor(colorTable: RGBColorPalette | null = null) {
        super();
        this.colorTable = colorTable ?? new RGBColorPalette();
    }

    public override getSizeInBytes(): number {
        return (
            this.xSize * this.ySize +
            3 * IndexedColorImageUncompressed.INT_SIZE_IN_BYTES +
            IndexedColorImageUncompressed.POINTER_SIZE_IN_BYTES
        );
    }

    /** Also moves the pixels the image holds to the new allocator */
    public override setArrayAllocator(inArrayAllocator: ArrayAllocator | null): void {
        super.setArrayAllocator(inArrayAllocator);
        if (this.data !== null) {
            const bytes: Uint8Array = this.getArrayAllocator().allocateUint8(this.data.length);
            const moved: Int8Array = new Int8Array(bytes.buffer, bytes.byteOffset, this.data.length);
            moved.set(this.data);
            this.data = moved;
        }
    }

    public init(w: number, h: number): boolean {
        return this.allocate(w, h);
    }

    public initNoFill(w: number, h: number): boolean {
        return this.allocate(w, h);
    }

    private allocate(w: number, h: number): boolean {
        try {
            // Java `byte`: a signed view of the bytes of the allocator
            const bytes = this.getArrayAllocator().allocateUint8(w * h);
            this.data = new Int8Array(bytes.buffer, bytes.byteOffset, bytes.length);
            this.xSize = w;
            this.ySize = h;
            return true;
        } catch {
            this.data = null;
            return false;
        }
    }

    public getXSize(): number {
        return this.xSize;
    }

    public getYSize(): number {
        return this.ySize;
    }

    public getRawImage(): Int8Array {
        return this.data!;
    }

    /** Java overload `putPixel(int x, int y, int val)`: clamps `val` to 0..255. */
    public putPixel(x: number, y: number, v: number): void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        this.data![index] = byte(v);
    }

    /**
    Java overload `putPixel(int x, int y, byte val)`: stores the signed byte
    as is. TypeScript numbers cannot select an overload by the Java `byte`
    type, so this overload has its own name.
    */
    public putPixelByte(x: number, y: number, v: number): void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        this.data![index] = v;
    }

    public override getPixel8bitGrayScale(x: number, y: number): number {
        checkArrayIndex(this.xSize * y + x, this.data!.length);
        return this.data![this.xSize * y + x]!;
    }

    public getPixel(x: number, y: number): number {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        return unsigned(this.data![index]!);
    }

    public override getPixelRgb(x: number, y: number): RGBPixel;
    public override getPixelRgb(x: number, y: number, p: RGBPixel): void;
    public override getPixelRgb(x: number, y: number, p?: RGBPixel): RGBPixel | void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        // Indexes beyond the palette take its last color
        const color: ColorRgb = this.colorTable.getColorAt(
            Math.min(VSDK.signedByte2unsignedInteger(this.data![index]!), this.colorTable.size() - 1),
        )!;

        const target: RGBPixel = p ?? new RGBPixel();
        target.r = VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.r() * 255.0 + 0.5));
        target.g = VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.g() * 255.0 + 0.5));
        target.b = VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.b() * 255.0 + 0.5));
        if (p) {
            return;
        }
        return target;
    }

    public getColorTable(): RGBColorPalette {
        return this.colorTable;
    }

    public setColorTable(p: RGBColorPalette): void {
        this.colorTable = p;
    }

    public putPixelRgb(x: number, y: number, p: RGBPixel): void {
        this.putPixel(
            x,
            y,
            this.colorTable.selectNearestIndexToRgb(
                new ColorRgb(unsigned(p.r) / 255, unsigned(p.g) / 255, unsigned(p.b) / 255),
            ),
        );
    }

    public exportToRgbImage(): RGBImageUncompressed {
        const o = new RGBImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) o.putPixel(x, y, this.getPixelRgb(x, y));
        return o;
    }

    public exportToRgbaImage(): RGBAImageUncompressed {
        const o = new RGBAImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) {
                const q = this.getPixel(x, y);
                o.putPixel(x, y, q, q, q, -128);
            }
        return o;
    }
}
