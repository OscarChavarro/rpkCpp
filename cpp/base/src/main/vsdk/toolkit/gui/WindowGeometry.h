#ifndef __WINDOW_GEOMETRY__
#define __WINDOW_GEOMETRY__

#include "java/lang/String.h"

/**
Size and place of a window in the X11 geometry syntax of the `-geometry`
option, `[=][<width>{xX}<height>][{+-}<xoffset>{+-}<yoffset>]`, with the
meaning of `XParseGeometry`, but without Xlib: any part may be missing, and
a negative offset (`-0` included) counts from the right or bottom edge of
the screen to the right or bottom edge of the window.
*/
class WindowGeometry {
  private:
    int width;
    int height;
    int x;
    int y;
    bool widthGiven;
    bool heightGiven;
    bool xGiven;
    bool yGiven;
    bool xNegative;
    bool yNegative;

    static bool readNumber(const char *text, int *position, int *value);

  public:
    /**
    A geometry with no part given
    */
    WindowGeometry();

    /**
    A geometry with the size given, and no place
    */
    WindowGeometry(int width, int height);

    /**
    @return true when `text` is a geometry; then `geometry` gets it
    */
    static bool parse(const java::String &text, WindowGeometry *geometry);

    bool isWidthGiven() const;
    bool isHeightGiven() const;
    bool isPositionGiven() const;
    bool isXGiven() const;
    bool isYGiven() const;
    bool isXNegative() const;
    bool isYNegative() const;
    int getWidth() const;
    int getHeight() const;

    /**
    The offsets as written: for a negative one, the value is zero or less
    */
    int getX() const;
    int getY() const;

    /**
    The width, or `defaultWidth` when it was not given
    */
    int resolveWidth(int defaultWidth) const;
    int resolveHeight(int defaultHeight) const;

    /**
    The left edge of a window `windowWidth` pixels wide on a screen
    `screenWidth` pixels wide, or `defaultX` when no x offset was given
    */
    int resolveX(int screenWidth, int windowWidth, int defaultX) const;
    int resolveY(int screenHeight, int windowHeight, int defaultY) const;

    /**
    The geometry in X11 syntax (`640x480+10-20`, `+0+0`, `800x600`)
    */
    java::String toString() const;

    bool equals(const WindowGeometry &other) const;
};

#endif
