package vsdk.toolkit.gui;

/**
Size and place of a window in the X11 geometry syntax of the `-geometry`
option, `WIDTHxHEIGHT+X+Y`: any part may be missing, and a negative offset
counts from the right or bottom edge of the screen. Parsing follows
`XParseGeometry`, without Xlib. Immutable.
*/
public final class WindowGeometry
{
    private final int width;
    private final int height;
    private final int x;
    private final int y;
    private final boolean widthGiven;
    private final boolean heightGiven;
    private final boolean xGiven;
    private final boolean yGiven;
    private final boolean xNegative;
    private final boolean yNegative;

    /**
    A geometry with no part given
    */
    public WindowGeometry()
    {
        this(0, 0, 0, 0, false, false, false, false, false, false);
    }

    /**
    A geometry with the size given, and no place
    */
    public WindowGeometry(int width, int height)
    {
        this(width, height, 0, 0, true, true, false, false, false, false);
    }

    private WindowGeometry(
        int width, int height, int x, int y,
        boolean widthGiven, boolean heightGiven, boolean xGiven, boolean yGiven,
        boolean xNegative, boolean yNegative)
    {
        this.width = width;
        this.height = height;
        this.x = x;
        this.y = y;
        this.widthGiven = widthGiven;
        this.heightGiven = heightGiven;
        this.xGiven = xGiven;
        this.yGiven = yGiven;
        this.xNegative = xNegative;
        this.yNegative = yNegative;
    }

    private static char charAt(String text, int index)
    {
        return index < text.length() ? text.charAt(index) : '\0';
    }

    /**
    Reads the decimal digits at `position[0]` (at least one), as
    XParseGeometry's ReadInteger without the sign, which the caller has read
    */
    private static boolean readNumber(String text, int[] position, int[] value)
    {
        int i = position[0];
        int result = 0;
        if ( charAt(text, i) < '0' || charAt(text, i) > '9' ) {
            return false;
        }
        while ( charAt(text, i) >= '0' && charAt(text, i) <= '9' ) {
            if ( result > 100000000 ) {
                return false;
            }
            result = result * 10 + (charAt(text, i) - '0');
            i++;
        }
        position[0] = i;
        value[0] = result;
        return true;
    }

    /**
    @return true when `text` is a geometry; then `geometry[0]` gets it
    */
    public static boolean parse(String text, WindowGeometry[] geometry)
    {
        // A NUL ends the text, as in C
        final int nul = text.indexOf('\0');
        final String s = nul < 0 ? text : text.substring(0, nul);
        int[] i = {0};
        int[] number = {0};
        int width = 0;
        int height = 0;
        int x = 0;
        int y = 0;
        boolean widthGiven = false;
        boolean heightGiven = false;
        boolean xGiven = false;
        boolean yGiven = false;
        boolean xNegative = false;
        boolean yNegative = false;
        if ( charAt(s, i[0]) == '=' ) {
            i[0]++;
        }
        char c = charAt(s, i[0]);
        if ( c != '\0' && c != '+' && c != '-' && c != 'x' && c != 'X' ) {
            if ( !readNumber(s, i, number) ) {
                return false;
            }
            width = number[0];
            widthGiven = true;
        }
        c = charAt(s, i[0]);
        if ( c == 'x' || c == 'X' ) {
            i[0]++;
            if ( !readNumber(s, i, number) ) {
                return false;
            }
            height = number[0];
            heightGiven = true;
        }
        c = charAt(s, i[0]);
        if ( c == '+' || c == '-' ) {
            xNegative = c == '-';
            i[0]++;
            if ( !readNumber(s, i, number) ) {
                return false;
            }
            x = xNegative ? -number[0] : number[0];
            xGiven = true;
            c = charAt(s, i[0]);
            if ( c == '+' || c == '-' ) {
                yNegative = c == '-';
                i[0]++;
                if ( !readNumber(s, i, number) ) {
                    return false;
                }
                y = yNegative ? -number[0] : number[0];
                yGiven = true;
            }
        }
        if ( charAt(s, i[0]) != '\0' || i[0] == 0 || (charAt(s, 0) == '=' && i[0] == 1) ) {
            return false;
        }
        geometry[0] = new WindowGeometry(width, height, x, y, widthGiven, heightGiven, xGiven, yGiven,
            xNegative, yNegative);
        return true;
    }

    public boolean isWidthGiven()
    {
        return widthGiven;
    }

    public boolean isHeightGiven()
    {
        return heightGiven;
    }

    public boolean isPositionGiven()
    {
        return xGiven || yGiven;
    }

    public boolean isXGiven()
    {
        return xGiven;
    }

    public boolean isYGiven()
    {
        return yGiven;
    }

    public boolean isXNegative()
    {
        return xNegative;
    }

    public boolean isYNegative()
    {
        return yNegative;
    }

    public int getWidth()
    {
        return width;
    }

    public int getHeight()
    {
        return height;
    }

    /**
    The offsets as written: for a negative one, the value is zero or less
    */
    public int getX()
    {
        return x;
    }

    public int getY()
    {
        return y;
    }

    /**
    The width, or `defaultWidth` when it was not given
    */
    public int resolveWidth(int defaultWidth)
    {
        return widthGiven ? width : defaultWidth;
    }

    public int resolveHeight(int defaultHeight)
    {
        return heightGiven ? height : defaultHeight;
    }

    /**
    The left edge of a window `windowWidth` pixels wide on a screen
    `screenWidth` pixels wide, or `defaultX` when no x offset was given
    */
    public int resolveX(int screenWidth, int windowWidth, int defaultX)
    {
        if ( !xGiven ) {
            return defaultX;
        }
        return xNegative ? screenWidth - windowWidth + x : x;
    }

    public int resolveY(int screenHeight, int windowHeight, int defaultY)
    {
        if ( !yGiven ) {
            return defaultY;
        }
        return yNegative ? screenHeight - windowHeight + y : y;
    }

    /**
    The geometry in X11 syntax (`640x480+10-20`, `+0+0`, `800x600`)
    */
    @Override
    public String toString()
    {
        StringBuilder text = new StringBuilder();
        if ( widthGiven ) {
            text.append(width);
        }
        if ( heightGiven ) {
            text.append('x');
            text.append(height);
        }
        if ( xGiven ) {
            text.append(xNegative ? '-' : '+');
            text.append(xNegative ? -x : x);
        }
        if ( yGiven ) {
            text.append(yNegative ? '-' : '+');
            text.append(yNegative ? -y : y);
        }
        return text.toString();
    }

    @Override
    public boolean equals(Object object)
    {
        if ( !(object instanceof WindowGeometry) ) {
            return false;
        }
        final WindowGeometry other = (WindowGeometry)object;
        return widthGiven == other.widthGiven && heightGiven == other.heightGiven
            && xGiven == other.xGiven && yGiven == other.yGiven
            && xNegative == other.xNegative && yNegative == other.yNegative
            && (!widthGiven || width == other.width) && (!heightGiven || height == other.height)
            && (!xGiven || x == other.x) && (!yGiven || y == other.y);
    }

    @Override
    public int hashCode()
    {
        return toString().hashCode() * 4 + (xNegative ? 2 : 0) + (yNegative ? 1 : 0);
    }
}
