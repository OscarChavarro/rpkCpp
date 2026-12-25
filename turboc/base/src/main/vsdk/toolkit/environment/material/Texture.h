#ifndef __TEXTURE__
#define __TEXTURE__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class Texture {
  private:
    int width;
    int height;
    int channels;
    /// OWN: deleted in `Texture::~Texture`.
    unsigned char *data; // First bytes correspond to bottom-left pixel (as in OpenGL)

    // C++ port note: not copyable (deleted in the cpp port): declared and
    // not defined
    Texture(const Texture &);
    Texture &operator=(const Texture &);

  public:
    Texture();
    /// BORROW: `inDataRef`: valid during the call; never deleted here.
    Texture(int inWidth, int inHeight, int inChannels, const unsigned char *inDataRef);
    ~Texture();

    int getWidth() const;
    int getHeight() const;
    int getChannels() const;
    /// BORROW (return): attribute `data`; never deleted by the caller.
    const unsigned char *getData() const;

    ColorRgb evaluateColor(double u, double v) const;
};

inline int
Texture::getWidth() const {
    return width;
}

inline int
Texture::getHeight() const {
    return height;
}

inline int
Texture::getChannels() const {
    return channels;
}

inline const unsigned char *
Texture::getData() const {
    return data;
}

#endif
