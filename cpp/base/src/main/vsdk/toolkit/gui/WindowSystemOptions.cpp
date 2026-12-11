#include "vsdk/toolkit/gui/WindowSystemOptions.h"

WindowSystemOptions::WindowSystemOptions(int defaultWidth, int defaultHeight, const char *defaultTitle, bool withFont):
    CommandLineOptionGroup("window", "Window system options"),
    display("display", "NAME", "X display to connect to.", nullptr),
    geometry("geometry", "Size and place of the window, in X11 syntax: WIDTHxHEIGHT+X+Y, any part may be "
        "missing, and a negative offset counts from the right or bottom edge of the screen.",
        makeDefaultGeometry(defaultWidth, defaultHeight)),
    title("title", "TEXT", "Title of the window.", defaultTitle),
    iconic("iconic", "Start with the window minimized.", false, false),
    font("fn", "FONT", "Font of the window system for the texts of the window.", nullptr),
    withFont(withFont),
    defaultWidth(defaultWidth),
    defaultHeight(defaultHeight)
{
    display.setToolkitNative(false);
    geometry.setToolkitNative(false);
    title.setToolkitNative(false);
    iconic.setToolkitNative(false);
    font.setToolkitNative(false);
    addOption(display);
    addOption(geometry);
    addOption(title);
    addOption(iconic);
    if ( withFont ) {
        addOption(font);
    }
}

WindowGeometry
WindowSystemOptions::makeDefaultGeometry(int width, int height) {
    if ( width <= 0 || height <= 0 ) {
        return WindowGeometry();
    }
    return WindowGeometry(width, height);
}

void
WindowSystemOptions::setPassedToToolkit(bool passToToolkit) {
    display.setPassedToToolkit(passToToolkit);
    geometry.setPassedToToolkit(passToToolkit);
    title.setPassedToToolkit(passToToolkit);
    iconic.setPassedToToolkit(passToToolkit);
    font.setPassedToToolkit(passToToolkit);
}

bool
WindowSystemOptions::isDisplayGiven() const {
    return display.isGiven();
}

const java::String &
WindowSystemOptions::getDisplayName() const {
    return display.getValue();
}

const WindowGeometry &
WindowSystemOptions::getGeometry() const {
    return geometry.getValue();
}

bool
WindowSystemOptions::isGeometryGiven() const {
    return geometry.isGiven();
}

int
WindowSystemOptions::getWindowWidth() const {
    return geometry.getValue().resolveWidth(defaultWidth);
}

int
WindowSystemOptions::getWindowHeight() const {
    return geometry.getValue().resolveHeight(defaultHeight);
}

const java::String &
WindowSystemOptions::getTitle() const {
    return title.getValue();
}

bool
WindowSystemOptions::isTitleGiven() const {
    return title.isGiven();
}

bool
WindowSystemOptions::isIconic() const {
    return iconic.getValue();
}

bool
WindowSystemOptions::hasFontOption() const {
    return withFont;
}

bool
WindowSystemOptions::isFontGiven() const {
    return withFont && font.isGiven();
}

const java::String &
WindowSystemOptions::getFontName() const {
    return font.getValue();
}
