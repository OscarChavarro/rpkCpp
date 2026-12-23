#ifndef __PIXEL_RGB__
#define __PIXEL_RGB__

class PixelRGB {
public:
    unsigned char red;
    unsigned char green;
    unsigned char blue;

    PixelRGB();
    PixelRGB(unsigned char inRed, unsigned char inGreen, unsigned char inBlue);
};

#endif
