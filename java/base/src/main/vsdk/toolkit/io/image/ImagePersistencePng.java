package vsdk.toolkit.io.image;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.zip.CRC32;
import java.util.zip.Deflater;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.IndexedColorImageUncompressed;
import vsdk.toolkit.media.RGBColorPalette;

/**
PNG (RFC 2083) writer for images with 8 bits per pixel and a palette, for `ImagePersistence.exportPNG_8bitIndexed`.

The images of 24 bits are written by the image helpers (`javax.imageio` in the awt module), but `javax.imageio` turns
a palette of grays into a PNG of gray levels, so the palette is kept here with Vitral's own code, with DEFLATE from
`java.util.zip.Deflater` and without any helper. It is the `encodeIndexed8` of the `ImagePersistencePng` of the
TypeScript port; the C++ port asks `libpng` for it.
*/
public final class ImagePersistencePng
{
    private static final int[] SIGNATURE = {137, 80, 78, 71, 13, 10, 26, 10};
    private static final int MAXIMUM_COLORS = 256;
    private static final int COLOR_TYPE_PALETTE = 3;

    private ImagePersistencePng()
    {
    }

    /**
    Encodes the image as a complete PNG file of 8 bits per pixel, in memory: its indexes and the first 256 colors of
    its color table. Indexes beyond the palette take its last color, as in `getPixelRgb`.
    @param img
    @return the bytes of the file, or null for an image without pixels or without colors
    */
    public static byte[] encodeIndexed8(IndexedColorImageUncompressed img)
    {
        final int width = img.getXSize();
        final int height = img.getYSize();
        final RGBColorPalette colorTable = img.getColorTable();
        final int colors = colorTable == null ? 0 : Math.min(colorTable.size(), MAXIMUM_COLORS);
        if ( width <= 0 || height <= 0 || colors == 0 ) {
            return null;
        }

        final byte[] palette = new byte[3 * colors];
        for ( int i = 0; i < colors; i++ ) {
            final ColorRgb color = colorTable.getColorAt(i);
            palette[3 * i] = toByte(color.r());
            palette[3 * i + 1] = toByte(color.g());
            palette[3 * i + 2] = toByte(color.b());
        }

        final byte[] raw = new byte[height * (1 + width)];
        int offset = 0;
        for ( int y = 0; y < height; y++ ) {
            raw[offset++] = 0; // Per-scanline filter type: none
            for ( int x = 0; x < width; x++ ) {
                raw[offset++] = (byte)Math.min(img.getPixel(x, y), colors - 1);
            }
        }

        final ByteArrayOutputStream png = new ByteArrayOutputStream();
        for ( int value : SIGNATURE ) {
            png.write(value);
        }
        writeChunk(png, "IHDR", buildHeader(width, height));
        writeChunk(png, "PLTE", palette);
        writeChunk(png, "IDAT", deflate(raw));
        writeChunk(png, "IEND", new byte[0]);
        return png.toByteArray();
    }

    private static byte[] buildHeader(int width, int height)
    {
        final ByteArrayOutputStream header = new ByteArrayOutputStream(13);
        writeInt(header, width);
        writeInt(header, height);
        header.write(8); // Bit depth
        header.write(COLOR_TYPE_PALETTE);
        header.write(0); // Compression method: deflate
        header.write(0); // Filter method: adaptive
        header.write(0); // Interlace method: none
        return header.toByteArray();
    }

    /**
    A component of a color, from 0.0 to 1.0, as a byte
    */
    private static byte toByte(double component)
    {
        return (byte)(int)(component * 255.0 + 0.5);
    }

    /**
    32 bits, big endian
    */
    private static void writeInt(ByteArrayOutputStream out, int value)
    {
        out.write(value >>> 24);
        out.write(value >>> 16);
        out.write(value >>> 8);
        out.write(value);
    }

    private static void writeChunk(ByteArrayOutputStream out, String type, byte[] data)
    {
        final byte[] name = type.getBytes(StandardCharsets.US_ASCII);
        final CRC32 crc = new CRC32();
        crc.update(name);
        crc.update(data);
        writeInt(out, data.length);
        out.write(name, 0, name.length);
        out.write(data, 0, data.length);
        writeInt(out, (int)crc.getValue());
    }

    private static byte[] deflate(byte[] raw)
    {
        final Deflater deflater = new Deflater();
        try {
            deflater.setInput(raw);
            deflater.finish();
            final ByteArrayOutputStream out = new ByteArrayOutputStream(raw.length / 2 + 64);
            final byte[] buffer = new byte[65536];
            while ( !deflater.finished() ) {
                out.write(buffer, 0, deflater.deflate(buffer));
            }
            return out.toByteArray();
        }
        finally {
            deflater.end();
        }
    }
}
