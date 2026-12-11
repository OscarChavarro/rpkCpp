#ifndef __WINDOW_SYSTEM_OPTIONS__
#define __WINDOW_SYSTEM_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "vsdk/toolkit/gui/WindowGeometryOption.h"

/**
The window system options that every program with a window accepts, in
the X Toolkit spelling and with its meaning, whatever library makes the
window (doc/commandLineOptions.md):

- `-display NAME`: the X display to connect to
- `-geometry WxH+X+Y`: size and place of the window (X11 syntax)
- `-title TEXT`: title of the window
- `-iconic`: start minimized
- `-fn FONT`: window system font, only for the programs that draw text with
  the fonts of the window system (`withFont`)

The program applies them through the adapter of its window library
(`XtSystem`, `GlutSystem`, `GlfwSystem`, `Gtk4System`, the Xlib framebuffer),
which warns about the ones that the library cannot honor. With Xt and GLUT
the options are written back to the arguments that the toolkit reads
(`setPassedToToolkit`).
*/
class WindowSystemOptions : public CommandLineOptionGroup {
  private:
    StringOption display;
    WindowGeometryOption geometry;
    StringOption title;
    FlagOption iconic;
    StringOption font;
    bool withFont;
    int defaultWidth;
    int defaultHeight;

    static WindowGeometry makeDefaultGeometry(int width, int height);

  public:
    /**
    @param defaultWidth width of the window when `-geometry` does not give
    one; zero or less when the program sizes the window itself (the Xlib
    framebuffer fills the work area of the desktop)
    @param defaultHeight height of the window when `-geometry` does not give one
    @param defaultTitle title of the window when `-title` is not given
    @param withFont whether the program offers `-fn`
    */
    WindowSystemOptions(int defaultWidth, int defaultHeight, const char *defaultTitle, bool withFont);

    /**
    Makes the parser keep the given options in the arguments it hands to the
    toolkit, for the libraries that read them themselves (Xt, GLUT)
    */
    void setPassedToToolkit(bool passToToolkit);

    bool isDisplayGiven() const;
    const java::String &getDisplayName() const;
    const WindowGeometry &getGeometry() const;
    bool isGeometryGiven() const;

    /**
    The width that `-geometry` gives, or the default one of the program
    */
    int getWindowWidth() const;
    int getWindowHeight() const;
    const java::String &getTitle() const;
    bool isTitleGiven() const;
    bool isIconic() const;
    bool hasFontOption() const;
    bool isFontGiven() const;
    const java::String &getFontName() const;
};

#endif
