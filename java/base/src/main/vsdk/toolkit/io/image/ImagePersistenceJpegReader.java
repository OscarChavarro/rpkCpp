package vsdk.toolkit.io.image;

import java.util.ArrayList;
import java.util.Arrays;

/**
Baseline JPEG (JFIF) decoder for `ImagePersistence.importRGB`, used when no
image helper (the awt module) reads JPEG files.

To render the same images as the C++ port, it follows the default
decompression path of libjpeg (IJG 6b, as kept by libjpeg-turbo) step by
step:
  - sequential Huffman decoding (SOF0 and SOF1), with restart markers;
  - the accurate integer inverse DCT (`jpeg_idct_islow` of `jidctint.c`) and
    its range limit table (`prepare_range_limit_table` of `jdmaster.c`);
  - "fancy" (triangle filter) upsampling of `jdsample.c` for the h2v1 and h2v2
    chroma subsamplings, and box replication for the other ratios;
  - the YCbCr to RGB tables of `jdcolor.c`.
Progressive, lossless and arithmetic coded files are not supported. It is the
`ImagePersistenceJpegReader` of the TypeScript port.
*/
public class ImagePersistenceJpegReader
{
    // Zig-zag order of the coefficients to their natural (row major) position
    private static final int[] NATURAL_ORDER = {
        0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14,
        21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60,
        61, 54, 47, 55, 62, 63,
    };

    // jidctint.c constants (CONST_BITS = 13)
    private static final int CONST_BITS = 13;
    private static final int PASS1_BITS = 2;
    private static final long FIX_0_298631336 = 2446;
    private static final long FIX_0_390180644 = 3196;
    private static final long FIX_0_541196100 = 4433;
    private static final long FIX_0_765366865 = 6270;
    private static final long FIX_0_899976223 = 7373;
    private static final long FIX_1_175875602 = 9633;
    private static final long FIX_1_501321110 = 12299;
    private static final long FIX_1_847759065 = 15137;
    private static final long FIX_1_961570560 = 16069;
    private static final long FIX_2_053119869 = 16819;
    private static final long FIX_2_562915447 = 20995;
    private static final long FIX_3_072711026 = 25172;

    // jdmaster.c prepare_range_limit_table, the post-IDCT part: indexed by the
    // IDCT output masked with RANGE_MASK (1023)
    private static final int[] IDCT_RANGE_LIMIT = buildIdctRangeLimit();

    private final byte[] data;
    private final int[][] quantTables = new int[4][];
    private final _HuffmanTable[] dcTables = new _HuffmanTable[4];
    private final _HuffmanTable[] acTables = new _HuffmanTable[4];
    private ArrayList<_Component> components = new ArrayList<_Component>();
    private int width = 0;
    private int height = 0;
    private int maxH = 1;
    private int maxV = 1;
    private int restartInterval = 0;
    private boolean frameRead = false;

    private static final class _HuffmanTable
    {
        private final int[] maxCode = new int[18];
        private final int[] valOffset = new int[17];
        private final byte[] values;

        // jdhuff.c jpeg_make_d_derived_tbl
        _HuffmanTable(byte[] counts, byte[] values)
        {
            this.values = values;
            int code = 0;
            int p = 0;
            for ( int l = 1; l <= 16; l++ ) {
                int count = counts[l - 1] & 0xFF;
                if ( count > 0 ) {
                    valOffset[l] = p - code;
                    p += count;
                    code += count;
                    maxCode[l] = code - 1;
                }
                else {
                    maxCode[l] = -1;
                }
                code <<= 1;
            }
            maxCode[17] = 0x7FFFFFFF;
        }

        int getMaxCode(int length)
        {
            return maxCode[length];
        }

        int getValue(int length, int code)
        {
            return values[(valOffset[length] + code) & 0xFF] & 0xFF;
        }
    }

    private static final class _Component
    {
        private final int id;
        private final int horizontalSampling;
        private final int verticalSampling;
        private final int quantTable;
        private _HuffmanTable dcTable = null;
        private _HuffmanTable acTable = null;
        private int prediction = 0;
        private int blocksPerLine = 0;
        private int blocksPerColumn = 0;
        private int downsampledWidth = 0;
        private int downsampledHeight = 0;
        private byte[] samples = new byte[0];

        _Component(int id, int horizontalSampling, int verticalSampling, int quantTable)
        {
            this.id = id;
            this.horizontalSampling = horizontalSampling;
            this.verticalSampling = verticalSampling;
            this.quantTable = quantTable;
        }
    }

    private static final class _BitReader
    {
        private final byte[] data;
        private int position;
        private int bitBuffer = 0;
        private int bitsLeft = 0;
        // A marker ends the entropy coded data: libjpeg feeds zeros after it
        private boolean markerFound = false;

        _BitReader(byte[] data, int position)
        {
            this.data = data;
            this.position = position;
        }

        int getPosition()
        {
            return position;
        }

        private int readBit()
        {
            if ( bitsLeft == 0 ) {
                int value = 0;
                if ( !markerFound && position < data.length ) {
                    value = data[position] & 0xFF;
                    if ( value == 0xFF ) {
                        int next = position + 1 < data.length ? data[position + 1] & 0xFF : 0xD9;
                        if ( next == 0x00 ) {
                            position += 2;
                        }
                        else {
                            markerFound = true;
                            value = 0;
                        }
                    }
                    else {
                        position++;
                    }
                }
                bitBuffer = value;
                bitsLeft = 8;
            }
            bitsLeft--;
            return (bitBuffer >> bitsLeft) & 1;
        }

        int receive(int length)
        {
            int value = 0;
            for ( int i = 0; i < length; i++ ) {
                value = (value << 1) | readBit();
            }
            return value;
        }

        // HUFF_EXTEND
        int receiveExtend(int length)
        {
            if ( length == 0 ) {
                return 0;
            }
            int value = receive(length);
            return value < (1 << (length - 1)) ? value - (1 << length) + 1 : value;
        }

        int decode(_HuffmanTable table)
        {
            int code = 0;
            for ( int l = 1; l <= 16; l++ ) {
                code = (code << 1) | readBit();
                if ( code <= table.getMaxCode(l) ) {
                    return table.getValue(l, code);
                }
            }
            // Corrupt data: libjpeg warns and answers 0
            return 0;
        }

        // Skips the restart marker expected after a restart interval
        void restart()
        {
            bitsLeft = 0;
            markerFound = false;
            while ( position + 1 < data.length ) {
                int current = data[position] & 0xFF;
                int next = data[position + 1] & 0xFF;
                if ( current == 0xFF && next >= 0xD0 && next <= 0xD7 ) {
                    position += 2;
                    return;
                }
                if ( current == 0xFF && next != 0x00 && next != 0xFF ) {
                    // Another marker: no restart marker here
                    return;
                }
                position++;
            }
        }
    }

    private ImagePersistenceJpegReader(byte[] data)
    {
        this.data = data;
    }

    private static int[] buildIdctRangeLimit()
    {
        int[] table = new int[1024];
        for ( int i = 0; i < 1024; i++ ) {
            if ( i < 128 ) {
                table[i] = 128 + i;
            }
            else if ( i < 384 ) {
                table[i] = 255;
            }
            else if ( i < 896 ) {
                table[i] = 0;
            }
            else {
                table[i] = i - 896;
            }
        }
        return table;
    }

    // Arithmetic right shift with rounding, as the DESCALE macro of libjpeg,
    // on 64 bits: the intermediate products of the IDCT can exceed 32 bits
    private static long descale(long x, int n)
    {
        return (x + (1L << (n - 1))) >> n;
    }

    /**
    @return the image (RGB triplets, top row first), or null when the data
    is not a supported JPEG
    */
    static _DecodedImage decode(byte[] data)
    {
        try {
            return new ImagePersistenceJpegReader(data).read();
        }
        catch ( RuntimeException e ) {
            return null;
        }
    }

    private int u8(int position)
    {
        return data[position] & 0xFF;
    }

    private int read16(int position)
    {
        return (u8(position) << 8) | u8(position + 1);
    }

    private _DecodedImage read()
    {
        if ( data.length < 4 || u8(0) != 0xFF || u8(1) != 0xD8 ) {
            return null;
        }
        int position = 2;
        while ( position + 3 < data.length ) {
            if ( u8(position) != 0xFF ) {
                position++;
                continue;
            }
            int marker = u8(position + 1);
            if ( marker == 0xFF ) {
                position++;
                continue;
            }
            if ( marker == 0xD9 ) {
                break;
            }
            if ( marker >= 0xD0 && marker <= 0xD7 ) {
                position += 2;
                continue;
            }
            int length = read16(position + 2);
            int segment = position + 4;
            switch ( marker ) {
              case 0xDB:
                readQuantTables(segment, segment + length - 2);
                break;
              case 0xC4:
                readHuffmanTables(segment, segment + length - 2);
                break;
              case 0xDD:
                restartInterval = read16(segment);
                break;
              case 0xC0:
              case 0xC1:
                readFrame(segment);
                break;
              case 0xC2:
              case 0xC3:
              case 0xC5:
              case 0xC6:
              case 0xC7:
              case 0xC9:
              case 0xCA:
              case 0xCB:
              case 0xCD:
              case 0xCE:
              case 0xCF:
                // Progressive, lossless, hierarchical or arithmetic coded
                return null;
              case 0xDA:
                position = readScan(segment);
                continue;
              default:
                break;
            }
            position += 2 + length;
        }
        if ( !frameRead ) {
            return null;
        }
        return toRgb();
    }

    private void readQuantTables(int start, int end)
    {
        int p = start;
        while ( p < end ) {
            int precision = u8(p) >> 4;
            int id = u8(p) & 15;
            p++;
            int[] table = new int[64];
            for ( int i = 0; i < 64; i++ ) {
                int value;
                if ( precision == 0 ) {
                    value = u8(p);
                    p++;
                }
                else {
                    value = read16(p);
                    p += 2;
                }
                table[NATURAL_ORDER[i]] = value;
            }
            quantTables[id & 3] = table;
        }
    }

    private void readHuffmanTables(int start, int end)
    {
        int p = start;
        while ( p < end ) {
            int tableClass = u8(p) >> 4;
            int id = u8(p) & 15;
            p++;
            byte[] counts = Arrays.copyOfRange(data, p, p + 16);
            p += 16;
            int total = 0;
            for ( int i = 0; i < 16; i++ ) {
                total += counts[i] & 0xFF;
            }
            byte[] values = Arrays.copyOfRange(data, p, Math.min(p + total, data.length));
            p += total;
            _HuffmanTable table = new _HuffmanTable(counts, values);
            if ( tableClass == 0 ) {
                dcTables[id & 3] = table;
            }
            else {
                acTables[id & 3] = table;
            }
        }
    }

    private static int ceilDiv(int a, int b)
    {
        return (a + b - 1) / b;
    }

    private void readFrame(int p)
    {
        if ( u8(p) != 8 ) {
            throw new IllegalStateException("only 8 bit JPEG samples are supported");
        }
        height = read16(p + 1);
        width = read16(p + 3);
        int count = u8(p + 5);
        components = new ArrayList<_Component>();
        for ( int i = 0; i < count; i++ ) {
            int q = p + 6 + i * 3;
            components.add(new _Component(u8(q), u8(q + 1) >> 4, u8(q + 1) & 15, u8(q + 2)));
        }
        if ( width <= 0 || height <= 0 || count == 0 ) {
            throw new IllegalStateException("invalid JPEG frame");
        }
        maxH = 1;
        maxV = 1;
        for ( _Component c : components ) {
            maxH = Math.max(maxH, c.horizontalSampling);
            maxV = Math.max(maxV, c.verticalSampling);
        }
        int mcusX = ceilDiv(width, 8 * maxH);
        int mcusY = ceilDiv(height, 8 * maxV);
        for ( _Component c : components ) {
            c.blocksPerLine = mcusX * c.horizontalSampling;
            c.blocksPerColumn = mcusY * c.verticalSampling;
            c.downsampledWidth = ceilDiv(width * c.horizontalSampling, maxH);
            c.downsampledHeight = ceilDiv(height * c.verticalSampling, maxV);
            c.samples = new byte[c.blocksPerLine * 8 * c.blocksPerColumn * 8];
        }
        frameRead = true;
    }

    // @return the position after the entropy coded data of the scan
    private int readScan(int p)
    {
        int count = u8(p);
        ArrayList<_Component> scanComponents = new ArrayList<_Component>();
        for ( int i = 0; i < count; i++ ) {
            int id = u8(p + 1 + i * 2);
            int tables = u8(p + 2 + i * 2);
            _Component c = null;
            for ( _Component candidate : components ) {
                if ( candidate.id == id ) {
                    c = candidate;
                    break;
                }
            }
            if ( c == null ) {
                throw new IllegalStateException("unknown JPEG scan component");
            }
            c.dcTable = dcTables[(tables >> 4) & 3];
            c.acTable = acTables[tables & 3];
            if ( (tables >> 4) > 3 || (tables & 15) > 3 || c.dcTable == null || c.acTable == null ) {
                throw new IllegalStateException("missing JPEG Huffman table");
            }
            c.prediction = 0;
            scanComponents.add(c);
        }
        int length = read16(p - 2);
        _BitReader reader = new _BitReader(data, p + length - 2);
        int[] coefficients = new int[64];

        int mcusX;
        int mcusY;
        boolean single = scanComponents.size() == 1;
        if ( single ) {
            // Non interleaved: one block per MCU, over the component size only
            _Component c = scanComponents.get(0);
            mcusX = ceilDiv(c.downsampledWidth, 8);
            mcusY = ceilDiv(c.downsampledHeight, 8);
        }
        else {
            mcusX = ceilDiv(width, 8 * maxH);
            mcusY = ceilDiv(height, 8 * maxV);
        }
        int mcusToRestart = restartInterval;
        for ( int mcuY = 0; mcuY < mcusY; mcuY++ ) {
            for ( int mcuX = 0; mcuX < mcusX; mcuX++ ) {
                if ( restartInterval > 0 ) {
                    if ( mcusToRestart == 0 ) {
                        reader.restart();
                        for ( _Component c : scanComponents ) {
                            c.prediction = 0;
                        }
                        mcusToRestart = restartInterval;
                    }
                    mcusToRestart--;
                }
                for ( _Component c : scanComponents ) {
                    int blocksH = single ? 1 : c.horizontalSampling;
                    int blocksV = single ? 1 : c.verticalSampling;
                    for ( int by = 0; by < blocksV; by++ ) {
                        for ( int bx = 0; bx < blocksH; bx++ ) {
                            decodeBlock(reader, c, coefficients);
                            int blockRow = mcuY * blocksV + by;
                            int blockColumn = mcuX * blocksH + bx;
                            inverseDct(c, coefficients, blockRow, blockColumn);
                        }
                    }
                }
            }
        }
        // The data ends at the next marker
        int position = reader.getPosition();
        while ( position + 1 < data.length ) {
            if ( u8(position) == 0xFF && u8(position + 1) != 0x00 ) {
                int marker = u8(position + 1);
                if ( marker < 0xD0 || marker > 0xD7 ) {
                    break;
                }
            }
            position++;
        }
        return position;
    }

    // jdhuff.c decode_mcu (sequential): coefficients in natural order
    private static void decodeBlock(_BitReader reader, _Component c, int[] coefficients)
    {
        Arrays.fill(coefficients, 0);
        int t = reader.decode(c.dcTable);
        c.prediction += reader.receiveExtend(t);
        coefficients[0] = c.prediction;
        for ( int k = 1; k < 64; k++ ) {
            int rs = reader.decode(c.acTable);
            int r = rs >> 4;
            int s = rs & 15;
            if ( s != 0 ) {
                k += r;
                if ( k > 63 ) {
                    break;
                }
                coefficients[NATURAL_ORDER[k]] = reader.receiveExtend(s);
            }
            else {
                if ( r != 15 ) {
                    break;
                }
                k += 15;
            }
        }
    }

    // jidctint.c jpeg_idct_islow
    private void inverseDct(_Component c, int[] input, int blockRow, int blockColumn)
    {
        int[] quant = quantTables[c.quantTable & 3];
        if ( quant == null ) {
            throw new IllegalStateException("missing JPEG quantization table");
        }
        long[] workspace = new long[64];

        // Pass 1: columns of the input, to the workspace
        for ( int column = 0; column < 8; column++ ) {
            if ( input[column + 8] == 0 && input[column + 16] == 0 && input[column + 24] == 0 &&
                 input[column + 32] == 0 && input[column + 40] == 0 && input[column + 48] == 0 &&
                 input[column + 56] == 0 ) {
                long dcValue = (long)input[column] * quant[column] * (1 << PASS1_BITS);
                for ( int i = 0; i < 8; i++ ) {
                    workspace[column + 8 * i] = dcValue;
                }
                continue;
            }
            long z2 = (long)input[column + 16] * quant[column + 16];
            long z3 = (long)input[column + 48] * quant[column + 48];
            long z1 = (z2 + z3) * FIX_0_541196100;
            long tmp2 = z1 + z3 * -FIX_1_847759065;
            long tmp3 = z1 + z2 * FIX_0_765366865;
            z2 = (long)input[column] * quant[column];
            z3 = (long)input[column + 32] * quant[column + 32];
            long tmp0 = (z2 + z3) * (1L << CONST_BITS);
            long tmp1 = (z2 - z3) * (1L << CONST_BITS);
            long tmp10 = tmp0 + tmp3;
            long tmp13 = tmp0 - tmp3;
            long tmp11 = tmp1 + tmp2;
            long tmp12 = tmp1 - tmp2;

            tmp0 = (long)input[column + 56] * quant[column + 56];
            tmp1 = (long)input[column + 40] * quant[column + 40];
            tmp2 = (long)input[column + 24] * quant[column + 24];
            tmp3 = (long)input[column + 8] * quant[column + 8];
            z1 = tmp0 + tmp3;
            z2 = tmp1 + tmp2;
            z3 = tmp0 + tmp2;
            long z4 = tmp1 + tmp3;
            long z5 = (z3 + z4) * FIX_1_175875602;
            tmp0 = tmp0 * FIX_0_298631336;
            tmp1 = tmp1 * FIX_2_053119869;
            tmp2 = tmp2 * FIX_3_072711026;
            tmp3 = tmp3 * FIX_1_501321110;
            z1 = z1 * -FIX_0_899976223;
            z2 = z2 * -FIX_2_562915447;
            z3 = z3 * -FIX_1_961570560;
            z4 = z4 * -FIX_0_390180644;
            z3 += z5;
            z4 += z5;
            tmp0 += z1 + z3;
            tmp1 += z2 + z4;
            tmp2 += z2 + z3;
            tmp3 += z1 + z4;

            int shift = CONST_BITS - PASS1_BITS;
            workspace[column] = descale(tmp10 + tmp3, shift);
            workspace[column + 56] = descale(tmp10 - tmp3, shift);
            workspace[column + 8] = descale(tmp11 + tmp2, shift);
            workspace[column + 48] = descale(tmp11 - tmp2, shift);
            workspace[column + 16] = descale(tmp12 + tmp1, shift);
            workspace[column + 40] = descale(tmp12 - tmp1, shift);
            workspace[column + 24] = descale(tmp13 + tmp0, shift);
            workspace[column + 32] = descale(tmp13 - tmp0, shift);
        }

        // Pass 2: rows of the workspace, to the samples (the shortcut of
        // libjpeg for rows without AC terms gives the same values)
        int stride = c.blocksPerLine * 8;
        int shift = CONST_BITS + PASS1_BITS + 3;
        byte[] samples = c.samples;
        for ( int row = 0; row < 8; row++ ) {
            int w = row * 8;
            long z2 = workspace[w + 2];
            long z3 = workspace[w + 6];
            long z1 = (z2 + z3) * FIX_0_541196100;
            long tmp2 = z1 + z3 * -FIX_1_847759065;
            long tmp3 = z1 + z2 * FIX_0_765366865;
            long tmp0 = (workspace[w] + workspace[w + 4]) * (1L << CONST_BITS);
            long tmp1 = (workspace[w] - workspace[w + 4]) * (1L << CONST_BITS);
            long tmp10 = tmp0 + tmp3;
            long tmp13 = tmp0 - tmp3;
            long tmp11 = tmp1 + tmp2;
            long tmp12 = tmp1 - tmp2;

            tmp0 = workspace[w + 7];
            tmp1 = workspace[w + 5];
            tmp2 = workspace[w + 3];
            tmp3 = workspace[w + 1];
            z1 = tmp0 + tmp3;
            z2 = tmp1 + tmp2;
            z3 = tmp0 + tmp2;
            long z4 = tmp1 + tmp3;
            long z5 = (z3 + z4) * FIX_1_175875602;
            tmp0 = tmp0 * FIX_0_298631336;
            tmp1 = tmp1 * FIX_2_053119869;
            tmp2 = tmp2 * FIX_3_072711026;
            tmp3 = tmp3 * FIX_1_501321110;
            z1 = z1 * -FIX_0_899976223;
            z2 = z2 * -FIX_2_562915447;
            z3 = z3 * -FIX_1_961570560;
            z4 = z4 * -FIX_0_390180644;
            z3 += z5;
            z4 += z5;
            tmp0 += z1 + z3;
            tmp1 += z2 + z4;
            tmp2 += z2 + z3;
            tmp3 += z1 + z4;

            int out = (blockRow * 8 + row) * stride + blockColumn * 8;
            samples[out] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp10 + tmp3, shift) & 1023)];
            samples[out + 7] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp10 - tmp3, shift) & 1023)];
            samples[out + 1] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp11 + tmp2, shift) & 1023)];
            samples[out + 6] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp11 - tmp2, shift) & 1023)];
            samples[out + 2] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp12 + tmp1, shift) & 1023)];
            samples[out + 5] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp12 - tmp1, shift) & 1023)];
            samples[out + 3] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp13 + tmp0, shift) & 1023)];
            samples[out + 4] = (byte)IDCT_RANGE_LIMIT[(int)(descale(tmp13 - tmp0, shift) & 1023)];
        }
    }

    // A sample of the downsampled plane, with the edges replicated
    private static int sampleAt(_Component c, int x, int y)
    {
        int row = Math.min(y, c.downsampledHeight - 1);
        int column = Math.max(0, Math.min(x, c.downsampledWidth - 1));
        return c.samples[row * c.blocksPerLine * 8 + column] & 0xFF;
    }

    // A component at full resolution (width x height), as jdsample.c
    private byte[] upsample(_Component c)
    {
        int stride = c.blocksPerLine * 8;
        int inWidth = c.downsampledWidth;
        int inHeight = c.downsampledHeight;
        byte[] input = c.samples;
        byte[] output = new byte[width * height];
        int hRatio = maxH / c.horizontalSampling;
        int vRatio = maxV / c.verticalSampling;
        boolean exactRatios = maxH % c.horizontalSampling == 0 && maxV % c.verticalSampling == 0;

        if ( exactRatios && hRatio == 1 && vRatio == 1 ) {
            for ( int y = 0; y < height; y++ ) {
                System.arraycopy(input, y * stride, output, y * width, width);
            }
            return output;
        }
        if ( exactRatios && hRatio == 2 && (vRatio == 1 || vRatio == 2) ) {
            // h2v1_fancy_upsample and h2v2_fancy_upsample
            int[] row = new int[inWidth * 2];
            int[] sums = new int[inWidth];
            for ( int y = 0; y < height; y++ ) {
                if ( vRatio == 1 ) {
                    for ( int x = 0; x < inWidth; x++ ) {
                        sums[x] = sampleAt(c, x, y);
                    }
                    fancyRow(row, inWidth, sums, 4, 1, 2);
                }
                else {
                    int inRow = y >> 1;
                    int otherRow = (y & 1) == 0 ? Math.max(inRow - 1, 0) : Math.min(inRow + 1, inHeight - 1);
                    for ( int x = 0; x < inWidth; x++ ) {
                        sums[x] = sampleAt(c, x, inRow) * 3 + sampleAt(c, x, otherRow);
                    }
                    fancyRow(row, inWidth, sums, 16, 8, 7);
                }
                for ( int x = 0; x < width; x++ ) {
                    output[y * width + x] = (byte)row[x];
                }
            }
            return output;
        }
        // int_upsample: box replication
        double hScale = (double)maxH / c.horizontalSampling;
        double vScale = (double)maxV / c.verticalSampling;
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                output[y * width + x] = (byte)sampleAt(c, (int)Math.floor(x / hScale),
                    (int)Math.floor(y / vScale));
            }
        }
        return output;
    }

    /*
    Horizontal triangle filter of jdsample.c over the column sums: h2v1
    (divisor 4, biases 1 and 2, sums of one sample) and h2v2 (divisor 16,
    biases 8 and 7, sums of 3 * nearer row + further row).
    */
    private static void fancyRow(int[] row, int inWidth, int[] sums, int divisor, int leftBias,
        int rightBias)
    {
        int shift = divisor == 4 ? 2 : 4;
        int last = sums[0];
        int current = last;
        for ( int x = 0; x < inWidth; x++ ) {
            int next = x + 1 < inWidth ? sums[x + 1] : current;
            if ( x == 0 ) {
                row[0] = divisor == 4 ? current : (current * 4 + 8) >> 4;
            }
            else {
                row[2 * x] = (current * 3 + last + leftBias) >> shift;
            }
            if ( x == inWidth - 1 ) {
                row[2 * x + 1] = divisor == 4 ? current : (current * 4 + 7) >> 4;
            }
            else {
                row[2 * x + 1] = (current * 3 + next + rightBias) >> shift;
            }
            last = current;
            current = next;
        }
    }

    private static int clamp(int v)
    {
        return v < 0 ? 0 : v > 255 ? 255 : v;
    }

    // jdcolor.c ycc_rgb_convert (and grayscale)
    private _DecodedImage toRgb()
    {
        byte[] pixels = new byte[width * height * 3];
        ArrayList<byte[]> planes = new ArrayList<byte[]>();
        for ( _Component c : components ) {
            planes.add(upsample(c));
        }
        if ( planes.size() == 1 ) {
            byte[] gray = planes.get(0);
            for ( int i = 0; i < width * height; i++ ) {
                pixels[i * 3] = gray[i];
                pixels[i * 3 + 1] = gray[i];
                pixels[i * 3 + 2] = gray[i];
            }
            return new _DecodedImage(width, height, 3, pixels, false);
        }
        if ( planes.size() != 3 ) {
            throw new IllegalStateException("only grayscale and YCbCr JPEG files are supported");
        }
        final int scaleBits = 16;
        final int oneHalf = 1 << (scaleBits - 1);
        int[] crR = new int[256];
        int[] cbB = new int[256];
        int[] crG = new int[256];
        int[] cbG = new int[256];
        for ( int i = 0; i < 256; i++ ) {
            int x = i - 128;
            crR[i] = (fix(1.402, scaleBits) * x + oneHalf) >> scaleBits;
            cbB[i] = (fix(1.772, scaleBits) * x + oneHalf) >> scaleBits;
            crG[i] = -fix(0.71414, scaleBits) * x;
            cbG[i] = -fix(0.34414, scaleBits) * x + oneHalf;
        }
        byte[] yPlane = planes.get(0);
        byte[] cbPlane = planes.get(1);
        byte[] crPlane = planes.get(2);
        for ( int i = 0; i < width * height; i++ ) {
            int y = yPlane[i] & 0xFF;
            int cb = cbPlane[i] & 0xFF;
            int cr = crPlane[i] & 0xFF;
            pixels[i * 3] = (byte)clamp(y + crR[cr]);
            pixels[i * 3 + 1] = (byte)clamp(y + ((cbG[cb] + crG[cr]) >> scaleBits));
            pixels[i * 3 + 2] = (byte)clamp(y + cbB[cb]);
        }
        return new _DecodedImage(width, height, 3, pixels, false);
    }

    private static int fix(double x, int scaleBits)
    {
        return (int)Math.floor(x * (1 << scaleBits) + 0.5);
    }
}
