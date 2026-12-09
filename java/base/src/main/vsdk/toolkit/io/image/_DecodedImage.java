package vsdk.toolkit.io.image;

/**
An image decoded by `ImagePersistencePngReader` or
`ImagePersistenceJpegReader`: 8 bit samples, top row first, RGBA quadruplets
for PNG and RGB triplets for JPEG (`DecodedPng` and `DecodedJpeg` of the
TypeScript port).
*/
final class _DecodedImage
{
    private final int width;
    private final int height;
    private final int channels;
    private final byte[] pixels;
    private final boolean alpha;

    _DecodedImage(int width, int height, int channels, byte[] pixels, boolean alpha)
    {
        this.width = width;
        this.height = height;
        this.channels = channels;
        this.pixels = pixels;
        this.alpha = alpha;
    }

    int getWidth()
    {
        return width;
    }

    int getHeight()
    {
        return height;
    }

    /** 4 (RGBA) for PNG, 3 (RGB) for JPEG */
    int getChannels()
    {
        return channels;
    }

    byte[] getPixels()
    {
        return pixels;
    }

    /** Whether the file has an alpha channel or a tRNS chunk */
    boolean hasAlpha()
    {
        return alpha;
    }
}
