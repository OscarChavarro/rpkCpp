package vsdk.toolkit.io.image;

import java.io.ByteArrayOutputStream;
import java.util.ArrayList;
import java.util.zip.DataFormatException;
import java.util.zip.Inflater;

/**
PNG decoder for `ImagePersistence.importRGB` and `importRGBA`, used when
neither the `NativeImageReader` library nor an image helper (the awt module)
reads PNG files.

As `ImagePersistence` writes PNG with Vitral's own code, this reads it with
Vitral's own code too, with DEFLATE from `java.util.zip.Inflater`. It answers
8 bit RGBA samples, as the C++ port asks libpng for: 16 bit samples are
stripped to their high byte (`png_set_strip_16`), palettes and gray levels
below 8 bits are expanded, `tRNS` becomes alpha and files without alpha are
opaque. Every color type, bit depth and Adam7 interlacing are read. It is the
`ImagePersistencePngReader` of the TypeScript port.
*/
public class ImagePersistencePngReader
{
    private static final int[] SIGNATURE = {137, 80, 78, 71, 13, 10, 26, 10};

    // Adam7 passes: start x, start y, step x, step y
    private static final int[][] ADAM7 = {
        {0, 0, 8, 8},
        {4, 0, 8, 8},
        {0, 4, 4, 8},
        {2, 0, 4, 4},
        {0, 2, 2, 4},
        {1, 0, 2, 2},
        {0, 1, 1, 2},
    };

    private static final int[][] NOT_INTERLACED = {{0, 0, 1, 1}};

    private ImagePersistencePngReader()
    {
    }

    /**
    @return the image, or null when the data is not a readable PNG
    */
    static _DecodedImage decode(byte[] data)
    {
        try {
            return read(data);
        }
        catch ( RuntimeException | DataFormatException e ) {
            return null;
        }
    }

    private static int u8(byte[] data, int position)
    {
        return data[position] & 0xFF;
    }

    private static long read32(byte[] data, int position)
    {
        return ((long)u8(data, position) << 24) | (u8(data, position + 1) << 16) |
            (u8(data, position + 2) << 8) | u8(data, position + 3);
    }

    private static byte[] slice(byte[] data, int start, int end)
    {
        int last = Math.min(Math.max(end, start), data.length);
        int first = Math.min(start, last);
        byte[] out = new byte[last - first];
        System.arraycopy(data, first, out, 0, out.length);
        return out;
    }

    private static byte[] inflate(byte[] compressed) throws DataFormatException
    {
        Inflater inflater = new Inflater();
        try {
            inflater.setInput(compressed);
            ByteArrayOutputStream out = new ByteArrayOutputStream(compressed.length * 4 + 64);
            byte[] buffer = new byte[65536];
            while ( !inflater.finished() ) {
                int count = inflater.inflate(buffer);
                if ( count == 0 && (inflater.needsInput() || inflater.needsDictionary()) ) {
                    throw new DataFormatException("truncated PNG image data");
                }
                out.write(buffer, 0, count);
            }
            return out.toByteArray();
        }
        finally {
            inflater.end();
        }
    }

    private static _DecodedImage read(byte[] data) throws DataFormatException
    {
        if ( data.length < SIGNATURE.length ) {
            return null;
        }
        for ( int i = 0; i < SIGNATURE.length; i++ ) {
            if ( u8(data, i) != SIGNATURE[i] ) {
                return null;
            }
        }
        long width = 0;
        long height = 0;
        int bitDepth = 0;
        int colorType = 0;
        int interlace = 0;
        byte[] palette = null;
        byte[] transparency = null;
        ArrayList<byte[]> idat = new ArrayList<byte[]>();
        int p = 8;
        while ( p + 8 <= data.length ) {
            long length = read32(data, p);
            String type = new String(new char[] {(char)u8(data, p + 4), (char)u8(data, p + 5),
                (char)u8(data, p + 6), (char)u8(data, p + 7)});
            long chunkEnd = Math.min((long)p + 8 + length, data.length);
            byte[] chunk = slice(data, p + 8, (int)chunkEnd);
            long next = (long)p + 12 + length;
            if ( type.equals("IHDR") ) {
                width = read32(chunk, 0);
                height = read32(chunk, 4);
                bitDepth = u8(chunk, 8);
                colorType = u8(chunk, 9);
                interlace = u8(chunk, 12);
            }
            else if ( type.equals("PLTE") ) {
                palette = chunk;
            }
            else if ( type.equals("tRNS") ) {
                transparency = chunk;
            }
            else if ( type.equals("IDAT") ) {
                idat.add(chunk);
            }
            else if ( type.equals("IEND") ) {
                break;
            }
            if ( next > Integer.MAX_VALUE ) {
                break;
            }
            p = (int)next;
        }
        if ( width <= 0 || height <= 0 || idat.isEmpty() ) {
            return null;
        }
        int channels;
        switch ( colorType ) {
          case 0: channels = 1; break;
          case 2: channels = 3; break;
          case 3: channels = 1; break;
          case 4: channels = 2; break;
          case 6: channels = 4; break;
          default: return null;
        }
        if ( colorType == 3 && palette == null ) {
            return null;
        }
        if ( width * height * 4 > Integer.MAX_VALUE ) {
            return null;
        }

        int total = 0;
        for ( byte[] chunk : idat ) {
            total += chunk.length;
        }
        byte[] compressed = new byte[total];
        int offset = 0;
        for ( byte[] chunk : idat ) {
            System.arraycopy(chunk, 0, compressed, offset, chunk.length);
            offset += chunk.length;
        }
        byte[] raw = inflate(compressed);

        int w = (int)width;
        int h = (int)height;
        byte[] pixels = new byte[w * h * 4];
        int bitsPerPixel = channels * bitDepth;
        int bytesPerPixel = Math.max(1, bitsPerPixel >> 3);
        int position = 0;
        int[][] passes = interlace == 1 ? ADAM7 : NOT_INTERLACED;
        for ( int[] pass : passes ) {
            int startX = pass[0];
            int startY = pass[1];
            int stepX = pass[2];
            int stepY = pass[3];
            int passWidth = (w - startX + stepX - 1) / stepX;
            int passHeight = (h - startY + stepY - 1) / stepY;
            if ( passWidth <= 0 || passHeight <= 0 ) {
                continue;
            }
            int rowBytes = (int)(((long)passWidth * bitsPerPixel + 7) / 8);
            byte[] previous = new byte[rowBytes];
            for ( int row = 0; row < passHeight; row++ ) {
                int filter = u8(raw, position);
                byte[] line = slice(raw, position + 1, position + 1 + rowBytes);
                if ( line.length != rowBytes ) {
                    throw new IllegalStateException("truncated PNG row");
                }
                position += 1 + rowBytes;
                unfilter(filter, line, previous, bytesPerPixel);
                int y = startY + row * stepY;
                for ( int column = 0; column < passWidth; column++ ) {
                    int x = startX + column * stepX;
                    storePixel(line, column, bitDepth, colorType, channels, palette, transparency,
                        pixels, (y * w + x) * 4);
                }
                previous = line;
            }
        }
        boolean hasAlpha = colorType == 4 || colorType == 6 || transparency != null;
        return new _DecodedImage(w, h, 4, pixels, hasAlpha);
    }

    private static void unfilter(int filter, byte[] line, byte[] previous, int bpp)
    {
        for ( int i = 0; i < line.length; i++ ) {
            int left = i >= bpp ? line[i - bpp] & 0xFF : 0;
            int up = previous[i] & 0xFF;
            int upLeft = i >= bpp ? previous[i - bpp] & 0xFF : 0;
            int predictor;
            switch ( filter ) {
              case 0:
                predictor = 0;
                break;
              case 1:
                predictor = left;
                break;
              case 2:
                predictor = up;
                break;
              case 3:
                predictor = (left + up) >> 1;
                break;
              case 4: {
                int estimate = left + up - upLeft;
                int distanceLeft = Math.abs(estimate - left);
                int distanceUp = Math.abs(estimate - up);
                int distanceUpLeft = Math.abs(estimate - upLeft);
                if ( distanceLeft <= distanceUp && distanceLeft <= distanceUpLeft ) {
                    predictor = left;
                }
                else if ( distanceUp <= distanceUpLeft ) {
                    predictor = up;
                }
                else {
                    predictor = upLeft;
                }
                break;
              }
              default:
                throw new IllegalStateException("unknown PNG filter type " + filter);
            }
            line[i] = (byte)(((line[i] & 0xFF) + predictor) & 0xFF);
        }
    }

    // Sample `index` of a row, at its full bit depth
    private static int sample(byte[] line, int index, int bitDepth)
    {
        if ( bitDepth == 8 ) {
            return line[index] & 0xFF;
        }
        if ( bitDepth == 16 ) {
            return ((line[index * 2] & 0xFF) << 8) | (line[index * 2 + 1] & 0xFF);
        }
        int bitPosition = index * bitDepth;
        int value = line[bitPosition >> 3] & 0xFF;
        int shift = 8 - bitDepth - (bitPosition & 7);
        return (value >> shift) & ((1 << bitDepth) - 1);
    }

    // A sample to 8 bits: the high byte of 16 bit ones, and gray levels below
    // 8 bits scaled to 0..255 (png_set_expand_gray_1_2_4_to_8)
    private static int to8(int value, int bitDepth)
    {
        if ( bitDepth == 16 ) {
            return value >> 8;
        }
        if ( bitDepth == 8 ) {
            return value;
        }
        return (value * 255) / ((1 << bitDepth) - 1);
    }

    private static int transparency16(byte[] transparency, int k)
    {
        return ((transparency[k * 2] & 0xFF) << 8) | (transparency[k * 2 + 1] & 0xFF);
    }

    private static void storePixel(byte[] line, int column, int bitDepth, int colorType,
        int channels, byte[] palette, byte[] transparency, byte[] out, int o)
    {
        int first = column * channels;
        switch ( colorType ) {
          case 0: {
            int gray = sample(line, first, bitDepth);
            int value = to8(gray, bitDepth);
            out[o] = (byte)value;
            out[o + 1] = (byte)value;
            out[o + 2] = (byte)value;
            boolean transparent = transparency != null && transparency.length >= 2 &&
                gray == transparency16(transparency, 0);
            out[o + 3] = (byte)(transparent ? 0 : 255);
            break;
          }
          case 2: {
            int r = sample(line, first, bitDepth);
            int g = sample(line, first + 1, bitDepth);
            int b = sample(line, first + 2, bitDepth);
            out[o] = (byte)to8(r, bitDepth);
            out[o + 1] = (byte)to8(g, bitDepth);
            out[o + 2] = (byte)to8(b, bitDepth);
            boolean transparent = transparency != null && transparency.length >= 6 &&
                r == transparency16(transparency, 0) && g == transparency16(transparency, 1) &&
                b == transparency16(transparency, 2);
            out[o + 3] = (byte)(transparent ? 0 : 255);
            break;
          }
          case 3: {
            int index = sample(line, first, bitDepth);
            out[o] = index * 3 < palette.length ? palette[index * 3] : 0;
            out[o + 1] = index * 3 + 1 < palette.length ? palette[index * 3 + 1] : 0;
            out[o + 2] = index * 3 + 2 < palette.length ? palette[index * 3 + 2] : 0;
            out[o + 3] = transparency != null && index < transparency.length ?
                transparency[index] : (byte)255;
            break;
          }
          case 4: {
            int value = to8(sample(line, first, bitDepth), bitDepth);
            out[o] = (byte)value;
            out[o + 1] = (byte)value;
            out[o + 2] = (byte)value;
            out[o + 3] = (byte)to8(sample(line, first + 1, bitDepth), bitDepth);
            break;
          }
          default: {
            out[o] = (byte)to8(sample(line, first, bitDepth), bitDepth);
            out[o + 1] = (byte)to8(sample(line, first + 1, bitDepth), bitDepth);
            out[o + 2] = (byte)to8(sample(line, first + 2, bitDepth), bitDepth);
            out[o + 3] = (byte)to8(sample(line, first + 3, bitDepth), bitDepth);
            break;
          }
        }
    }
}
