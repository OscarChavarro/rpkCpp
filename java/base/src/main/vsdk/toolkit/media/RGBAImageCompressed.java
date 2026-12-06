package vsdk.toolkit.media;
import java.io.Serial;
import java.nio.ByteBuffer;
import java.util.Arrays;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
Compressed RGBA image storage. Pixel-level access is intentionally unsupported
because the contents remain in GPU-ready compressed blocks.
*/
public class RGBAImageCompressed extends Image implements Cloneable
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20260430L;

    public static final int COMPRESSION_UNKNOWN = 0;
    public static final int COMPRESSION_DXT1 = 1;
    public static final int COMPRESSION_DXT3 = 3;
    public static final int COMPRESSION_DXT5 = 5;

    private byte data[];
    transient private ByteBuffer directData;
    private int xSize;
    private int ySize;
    private int compressionFormat;
    private int compressedDataSize;

    public RGBAImageCompressed()
    {
        data = null;
        directData = null;
        xSize = 0;
        ySize = 0;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
    }

    public void dettach()
    {
        data = null;
        directData = null;
    }

    @Override
    public int getSizeInBytes()
    {
        int dataSize = data == null ? 0 : data.length;
        return dataSize + 4*INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
    }

    @Override
    public boolean init(int width, int height)
    {
        xSize = width;
        ySize = height;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
        data = new byte[0];
        directData = ByteBuffer.allocateDirect(0);
        return true;
    }

    @Override
    public boolean initNoFill(int width, int height)
    {
        return init(width, height);
    }

    public boolean initCompressed(
        int width,
        int height,
        int compressionFormat,
        byte compressedData[])
    {
        if ( width <= 0 || height <= 0 || compressedData == null ) {
            data = null;
            directData = null;
            xSize = 0;
            ySize = 0;
            this.compressionFormat = COMPRESSION_UNKNOWN;
            compressedDataSize = 0;
            return false;
        }

        xSize = width;
        ySize = height;
        this.compressionFormat = compressionFormat;
        compressedDataSize = calculateTopLevelDataSize(width, height, compressionFormat);
        if ( compressedData.length < compressedDataSize ) {
            data = null;
            directData = null;
            xSize = 0;
            ySize = 0;
            this.compressionFormat = COMPRESSION_UNKNOWN;
            compressedDataSize = 0;
            return false;
        }
        data = Arrays.copyOf(compressedData, compressedData.length);
        directData = ByteBuffer.allocateDirect(data.length);
        directData.put(data);
        directData.rewind();
        return true;
    }

    public void setRawImage(
        int width,
        int height,
        int compressionFormat,
        byte compressedData[])
    {
        initCompressed(width, height, compressionFormat, compressedData);
    }

    public int getCompressionFormat()
    {
        return compressionFormat;
    }

    public int getCompressedDataSize()
    {
        return compressedDataSize;
    }

    public byte[] getRawImage()
    {
        return data;
    }

    public ByteBuffer getRawImageDirectBuffer()
    {
        directData.rewind();
        return directData;
    }

    @Override
    public int getXSize()
    {
        return xSize;
    }

    @Override
    public int getYSize()
    {
        return ySize;
    }

    public void putPixel(int x, int y, byte r, byte g, byte b)
    {
        reportUnsupportedPixelAccess("putPixel");
    }

    public void putPixel(int x, int y, byte r, byte g, byte b, byte a)
    {
        reportUnsupportedPixelAccess("putPixel");
    }

    public void putPixel(int x, int y, RGBAPixel p)
    {
        reportUnsupportedPixelAccess("putPixel");
    }

    @Override
    public void putPixelRgb(int x, int y, RGBPixel p)
    {
        reportUnsupportedPixelAccess("putPixelRgb");
    }

    public RGBAPixel getPixel(int x, int y)
    {
        reportUnsupportedPixelAccess("getPixel");
        return new RGBAPixel();
    }

    @Override
    public RGBPixel getPixelRgb(int x, int y)
    {
        reportUnsupportedPixelAccess("getPixelRgb");
        return new RGBPixel();
    }

    public void getPixelRgba(int x, int y, RGBAPixel p)
    {
        reportUnsupportedPixelAccess("getPixelRgba");
    }

    @Override
    public void getPixelRgb(int x, int y, RGBPixel p)
    {
        reportUnsupportedPixelAccess("getPixelRgb");
    }

    @Override
    public RGBAImageCompressed clone() throws CloneNotSupportedException
    {
        super.clone();
        RGBAImageCompressed copy = new RGBAImageCompressed();
        copy.initCompressed(xSize, ySize, compressionFormat, data);
        return copy;
    }

    public static int calculateTopLevelDataSize(
        int width,
        int height,
        int compressionFormat)
    {
        int blockSize;

        if ( compressionFormat == COMPRESSION_DXT1 ) {
            blockSize = 8;
        }
        else if ( compressionFormat == COMPRESSION_DXT3 ||
                  compressionFormat == COMPRESSION_DXT5 ) {
            blockSize = 16;
        }
        else {
            return 0;
        }

        int blockWidth = Math.max(1, (width + 3) / 4);
        int blockHeight = Math.max(1, (height + 3) / 4);
        return blockWidth * blockHeight * blockSize;
    }

    /**
    Decodes the DXT1, DXT3 or DXT5 data (i.e. for renderers without S3TC
    texture support).
    @return r, g, b, a bytes of each pixel, row by row from the first row of
    the data (as uploaded to a texture), or null if the format is not one of
    them
    */
    public byte[] decompressToRgba()
    {
        int fmt = compressionFormat;
        if ( data == null ) {
            return null;
        }
        if ( fmt != COMPRESSION_DXT1 &&
             fmt != COMPRESSION_DXT3 &&
             fmt != COMPRESSION_DXT5 ) {
            Logger.reportMessage(
                null,
                VSDK.ERROR,
                "decompressToRgba",
                "Cannot decompress format: " + fmt);
            return null;
        }

        int width = xSize;
        int height = ySize;
        byte[] src = data;
        byte[] rgba = new byte[width * height * 4];

        int blockSize = (fmt == COMPRESSION_DXT1) ? 8 : 16;
        int blockCountX = Math.max(1, (width  + 3) / 4);
        int blockCountY = Math.max(1, (height + 3) / 4);
        int srcOffset = 0;

        for ( int by = 0; by < blockCountY; by++ ) {
            for ( int bx = 0; bx < blockCountX; bx++ ) {
                int alphaOffset = srcOffset;
                int colorOffset = (fmt == COMPRESSION_DXT1)
                    ? srcOffset
                    : srcOffset + 8;

                // Decode the 4x4 colour block (DXT1 core)
                int c0 = readUShort(src, colorOffset);
                int c1 = readUShort(src, colorOffset + 2);
                int lookup = readInt(src, colorOffset + 4);

                int[] cr = new int[4];
                int[] cg = new int[4];
                int[] cb = new int[4];
                int[] ca = new int[4];
                decodeRgb565(c0, cr, cg, cb, 0);
                decodeRgb565(c1, cr, cg, cb, 1);
                ca[0] = 255; ca[1] = 255; ca[2] = 255; ca[3] = 255;

                if ( fmt == COMPRESSION_DXT1 ) {
                    if ( c0 > c1 ) {
                        cr[2] = (2*cr[0] + cr[1]) / 3;
                        cg[2] = (2*cg[0] + cg[1]) / 3;
                        cb[2] = (2*cb[0] + cb[1]) / 3;
                        cr[3] = (cr[0] + 2*cr[1]) / 3;
                        cg[3] = (cg[0] + 2*cg[1]) / 3;
                        cb[3] = (cb[0] + 2*cb[1]) / 3;
                    }
                    else {
                        cr[2] = (cr[0] + cr[1]) / 2;
                        cg[2] = (cg[0] + cg[1]) / 2;
                        cb[2] = (cb[0] + cb[1]) / 2;
                        cr[3] = 0; cg[3] = 0; cb[3] = 0; ca[3] = 0;
                    }
                }
                else {
                    cr[2] = (2*cr[0] + cr[1]) / 3;
                    cg[2] = (2*cg[0] + cg[1]) / 3;
                    cb[2] = (2*cb[0] + cb[1]) / 3;
                    cr[3] = (cr[0] + 2*cr[1]) / 3;
                    cg[3] = (cg[0] + 2*cg[1]) / 3;
                    cb[3] = (cb[0] + 2*cb[1]) / 3;
                }

                for ( int py = 0; py < 4; py++ ) {
                    for ( int px = 0; px < 4; px++ ) {
                        int pixX = bx * 4 + px;
                        int pixY = by * 4 + py;
                        if ( pixX >= width || pixY >= height ) {
                            continue;
                        }
                        int idx = (lookup >> (2 * (py * 4 + px))) & 0x3;
                        int dstBase = (pixY * width + pixX) * 4;

                        rgba[dstBase + 0] = (byte)cr[idx];
                        rgba[dstBase + 1] = (byte)cg[idx];
                        rgba[dstBase + 2] = (byte)cb[idx];

                        if ( fmt == COMPRESSION_DXT1 ) {
                            rgba[dstBase + 3] = (byte)ca[idx];
                        }
                        else if ( fmt == COMPRESSION_DXT3 ) {
                            // 4-bit alpha per pixel packed in first 8 bytes
                            int alphaShift = (py * 4 + px) * 4;
                            int alphaVal = (src[alphaOffset + alphaShift / 8] >> (alphaShift % 8)) & 0xF;
                            rgba[dstBase + 3] = (byte)((alphaVal << 4) | alphaVal);
                        }
                        else {
                            // DXT5: interpolated alpha
                            int a0 = src[alphaOffset] & 0xFF;
                            int a1 = src[alphaOffset + 1] & 0xFF;
                            int[] aTable = buildAlphaTable(a0, a1);
                            long alphaBits = readAlphaBits(src, alphaOffset + 2);
                            int aIdx = (int)((alphaBits >> (3 * (py * 4 + px))) & 0x7);
                            rgba[dstBase + 3] = (byte)aTable[aIdx];
                        }
                    }
                }

                srcOffset += blockSize;
            }
        }

        return rgba;
    }

    private static int readUShort(byte[] data, int offset)
    {
        return ((data[offset] & 0xFF)) | ((data[offset + 1] & 0xFF) << 8);
    }

    private static int readInt(byte[] data, int offset)
    {
        return (data[offset] & 0xFF)
            | ((data[offset + 1] & 0xFF) << 8)
            | ((data[offset + 2] & 0xFF) << 16)
            | ((data[offset + 3] & 0xFF) << 24);
    }

    private static long readAlphaBits(byte[] data, int offset)
    {
        long v = 0;
        for ( int i = 0; i < 6; i++ ) {
            v |= ((long)(data[offset + i] & 0xFF)) << (8 * i);
        }
        return v;
    }

    private static void decodeRgb565(int packed, int[] r, int[] g, int[] b, int idx)
    {
        r[idx] = ((packed >> 11) & 0x1F) * 255 / 31;
        g[idx] = ((packed >>  5) & 0x3F) * 255 / 63;
        b[idx] = ( packed        & 0x1F) * 255 / 31;
    }

    private static int[] buildAlphaTable(int a0, int a1)
    {
        int[] t = new int[8];
        t[0] = a0;
        t[1] = a1;
        if ( a0 > a1 ) {
            t[2] = (6*a0 + 1*a1) / 7;
            t[3] = (5*a0 + 2*a1) / 7;
            t[4] = (4*a0 + 3*a1) / 7;
            t[5] = (3*a0 + 4*a1) / 7;
            t[6] = (2*a0 + 5*a1) / 7;
            t[7] = (1*a0 + 6*a1) / 7;
        }
        else {
            t[2] = (4*a0 + 1*a1) / 5;
            t[3] = (3*a0 + 2*a1) / 5;
            t[4] = (2*a0 + 3*a1) / 5;
            t[5] = (1*a0 + 4*a1) / 5;
            t[6] = 0;
            t[7] = 255;
        }
        return t;
    }

    private void reportUnsupportedPixelAccess(String method)
    {
        Logger.reportMessage(
            this,
            VSDK.FATAL_ERROR,
            method,
            "Pixel access is not implemented for RGBAImageCompressed.");
    }
}
