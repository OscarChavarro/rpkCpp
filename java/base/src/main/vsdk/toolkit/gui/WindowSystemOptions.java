package vsdk.toolkit.gui;

import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The window system options of every program that opens a window, in the X
Toolkit spelling (doc/commandLineOptions.md, §5): `-display`, `-geometry`,
`-title`, `-iconic` and, for programs that draw text with window system
fonts, `-fn`. Each window library applies them through its adapter (Java:
`AwtSystem.applyWindowSystemOptions`).
*/
public class WindowSystemOptions extends CommandLineOptionGroup
{
    private final StringOption display;
    private final WindowGeometryOption geometry;
    private final StringOption title;
    private final FlagOption iconic;
    private final StringOption font;
    private final boolean withFont;
    private final int defaultWidth;
    private final int defaultHeight;

    /**
    @param defaultWidth width of the window when `-geometry` does not give
    one; zero or less when the program sizes the window itself (it fills
    the work area of the desktop)
    @param defaultHeight height of the window when `-geometry` does not give one
    @param defaultTitle title of the window when `-title` is not given
    @param withFont whether the program offers `-fn`
    */
    public WindowSystemOptions(int defaultWidth, int defaultHeight, String defaultTitle, boolean withFont)
    {
        super("window", "Window system options");
        display = new StringOption("display", "NAME", "X display to connect to.", null);
        geometry = new WindowGeometryOption("geometry", "Size and place of the window, in X11 syntax: "
            + "WIDTHxHEIGHT+X+Y, any part may be missing, and a negative offset counts from the right or "
            + "bottom edge of the screen.",
            makeDefaultGeometry(defaultWidth, defaultHeight));
        title = new StringOption("title", "TEXT", "Title of the window.", defaultTitle);
        iconic = new FlagOption("iconic", "Start with the window minimized.", false, false);
        font = new StringOption("fn", "FONT", "Font of the window system for the texts of the window.", null);
        this.withFont = withFont;
        this.defaultWidth = defaultWidth;
        this.defaultHeight = defaultHeight;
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

    private static WindowGeometry makeDefaultGeometry(int width, int height)
    {
        if ( width <= 0 || height <= 0 ) {
            return new WindowGeometry();
        }
        return new WindowGeometry(width, height);
    }

    /**
    Makes the parser keep the given options in the arguments it hands to the
    toolkit, for the libraries that read them themselves (Xt, GLUT)
    */
    public void setPassedToToolkit(boolean passToToolkit)
    {
        display.setPassedToToolkit(passToToolkit);
        geometry.setPassedToToolkit(passToToolkit);
        title.setPassedToToolkit(passToToolkit);
        iconic.setPassedToToolkit(passToToolkit);
        font.setPassedToToolkit(passToToolkit);
    }

    public boolean isDisplayGiven()
    {
        return display.isGiven();
    }

    public String getDisplayName()
    {
        return display.getValue();
    }

    public WindowGeometry getGeometry()
    {
        return geometry.getValue();
    }

    public boolean isGeometryGiven()
    {
        return geometry.isGiven();
    }

    /**
    The width that `-geometry` gives, or the default one of the program
    */
    public int getWindowWidth()
    {
        return geometry.getValue().resolveWidth(defaultWidth);
    }

    public int getWindowHeight()
    {
        return geometry.getValue().resolveHeight(defaultHeight);
    }

    /**
    The title of the window. Not `getTitle`, unlike C++: in Java that would
    override the title of the option group, `CommandLineOptionGroup.getTitle`
    */
    public String getWindowTitle()
    {
        return title.getValue();
    }

    public boolean isTitleGiven()
    {
        return title.isGiven();
    }

    public boolean isIconic()
    {
        return iconic.getValue();
    }

    public boolean hasFontOption()
    {
        return withFont;
    }

    public boolean isFontGiven()
    {
        return withFont && font.isGiven();
    }

    public String getFontName()
    {
        return font.getValue();
    }
}
