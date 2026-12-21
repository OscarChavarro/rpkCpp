#ifndef __IMAGE_PERSISTENCE__
#define __IMAGE_PERSISTENCE__

#include "java/io/File.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
class Image;
class RGBImageFloatUncompressed;
class RGBImageUncompressed;
class RGBAImageUncompressed;
class RGBAImageCompressed;
class IndexedColorImageUncompressed;

/**
This class is a front end through which images of various formats can be
exported and/or imported to/from files.

This class follows a Singleton design pattern.
*/
class ImagePersistence {

public:
    /**
    Given the filename of an input data file which contains an image, this
    method tries to recognize the file format and load the contents of it
    to the image.

    @param inImageFd - The file containing the image
    @return An RGBImageUncompressed entity that contains the image loaded in memory.
    */
    static RGBImageUncompressed* importRGB(const java::File& inImageFd);

    static IndexedColorImageUncompressed* importIndexedColor(const java::File& inImageFd);

    /**
    Given the filename of an input data file which contains an image, this
    method tries to recognize the file format and load the contents of it
    to the image.

    @param inImageFd - The file containing the image
    @return An RGBAImageUncompressed entity that contains the image loaded in memory.
    */
    static RGBAImageUncompressed* importRGBA(const java::File& inImageFd);

    /**
    Generic image import that may return compressed or uncompressed images
    depending on format support.
    */
    static Image* importImage(const java::File& inImageFd);

    /**
    This method writes the contents of the specified image to a file in
    binary RGB PPM format (i.e. P6 PPM sub-format). Returns true if everything
    works fine, false if something fails.
    @param fd
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportPPM(const java::File& fd, Image* img);

    /**
    Same as exportPPM over a file, but writing on the given stream (e.g. a
    compressed or piped stream), which is not closed.
    @param os
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportPPM(java::OutputStream& os, Image* img);

    /**
    This method writes the contents of the specified high dynamic range image
    to a file in the RGBE format of the Radiance system (.pic or .hdr files),
    keeping the unbounded range of its components (see ImagePersistenceRgbe).
    @param fd
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportRGBE(const java::File& fd, const RGBImageFloatUncompressed* img);

    /**
    Same as exportRGBE over a file, but writing on the given stream, which is
    not closed.
    @param os
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportRGBE(java::OutputStream& os, const RGBImageFloatUncompressed* img);

    /**
    Loads a high dynamic range image from a file in the RGBE format of the
    Radiance system (.pic or .hdr files).
    @param inImageFd - The file containing the image
    @return the image, to be deleted by the caller, or nullptr if the file
    could not be read as an RGBE image
    */
    static RGBImageFloatUncompressed* importRGBE(const java::File& inImageFd);

    /**
    This method writes the contents of the specified image to a file in
    JPEG format. Returns true if everything works fine, false if something fails.
    JPEG support must be compiled with -DWITH_JPEG=ON.
    @param fd
    @param img
    @param quality JPEG quality (0-100)
    @return true if export was successful, false otherwise
    */
    static bool exportJPEG(const java::File& fd, Image* img, int quality = 85);

    /**
    Tells whether `exportPNG` can write PNG images: true when the library was
    compiled with PNG support (-DWITH_PNG=ON), false when `exportPNG` would
    only report that it is not compiled in.
    @return true if PNG export is available
    */
    static bool isPngExportAvailable();

    /**
    This method writes the contents of the specified image to a file in
    PNG format. Returns true if everything works fine, false if something fails.
    PNG support must be compiled with -DWITH_PNG=ON.
    @param fd
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportPNG(const java::File& fd, Image* img);

    /**
    Same as exportPNG over a file, but writing on the given stream (e.g. a
    compressed or piped stream), which is not closed.
    PNG support must be compiled with -DWITH_PNG=ON.
    @param os
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportPNG(java::OutputStream& os, Image* img);

    /**
    This method writes the contents of the specified image to a file in
    PNG format with 8 bits per pixel and a palette (color type 3): the
    indexes of the image and the first 256 colors of its color table.
    Indexes beyond the palette take its last color, as in getPixelRgb.
    PNG support must be compiled with -DWITH_PNG=ON.
    @param fd
    @param img
    @return true if export was successful, false otherwise (also for an
    image without pixels or without colors)
    */
    static bool exportPNG_8bitIndexed(const java::File& fd, IndexedColorImageUncompressed* img);

    /**
    Same as exportPNG_8bitIndexed over a file, but writing on the given
    stream, which is not closed.
    PNG support must be compiled with -DWITH_PNG=ON.
    @param os
    @param img
    @return true if export was successful, false otherwise
    */
    static bool exportPNG_8bitIndexed(java::OutputStream& os, IndexedColorImageUncompressed* img);

private:
    static bool isTextComment(const java::String& line);
    static java::String* extractExtensionFromFile(const java::File& fd);
};

#endif
