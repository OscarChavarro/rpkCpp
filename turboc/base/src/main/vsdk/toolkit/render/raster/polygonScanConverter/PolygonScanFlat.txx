/**
Generic Convex Polygon Scan Conversion and Clipping
by Paul Heckbert
from "Graphics Gems", Academic Press, 1990

Does no interpolations, for flat shading without Z buffering etc... PhB

Point-sampled scan conversion of convex polygons

Paul Heckbert 1985, Dec 1989

Note that original algorithm is available at
https://github.com/erich666/GraphicsGems/tree/master/gems/PolyScan
*/

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/raster/polygonScanConverter/PolygonScanConverter.h"
/**
Put intersection of line Y = y + 0.5 with edge between positions
p1 and p2 in sx, put change with respect to y in dsx
*/
template <class Sample>
inline void
PolygonScanConverter<Sample>::incrementalizeYFlat(const PolygonVertex &p1, const PolygonVertex &p2, int y, double &sx, double &dsx) {
    double dy = p2.getSy() - p1.getSy();
    if ( dy == 0.0 ) {
        dy = 1.0;
    }
    const double frac = y + 0.5 - p1.getSy();

    // Interpolate only sx
    dsx = (p2.getSx() - p1.getSx()) / dy;
    sx = p1.getSx() + dsx * frac;
}

/**
Output scanline by sampling polygon at Y = y + 0.5
*/
template <class Sample>
void
PolygonScanConverter<Sample>::scanlineFlat(Sample *samplesRef, int stride, Sample value, int y, double lSx, double rSx, const RasterRectangle2D *winRef) {
    int lx = (int)(Math::ceil(lSx - 0.5));
    if ( lx < winRef->getMinX() ) {
        lx = winRef->getMinX();
    }

    int rx = (int)(Math::floor(rSx - 0.5));
    if ( rx > winRef->getMaxX() ) {
        rx = winRef->getMaxX();
    }
    if ( lx > rx ) {
        return;
    }

    const int rowStart = y * stride;
    for ( int x = lx; x <= rx; x++ ) {
        // Scan in x, generating pixels
        samplesRef[rowStart + x] = value;
    }
}

/**
Scan convert a polygon, calling pixelProc at each pixel with an
interpolated Poly_vert structure.  Polygon can be clockwise or ccw.
Polygon is clipped in 2-D to win, the screen space window.

Scan conversion is done on the basis of Poly_vert fields sx and sy.
These two must always be interpolated, and only they have special meaning
to this code; any other fields are blindly interpolated regardless of
their semantics.

The pixelProc subroutine takes the arguments:

pixelProc(x, y, point)
int x, y;
Poly_vert *point;

All the fields of point indicated by p->mask will be valid inside pixelProc
except sx and sy.  If they were computed, they would have values
sx=x+.5 and sy=y+.5, since sampling is done at pixel centers

p: polygon
win: 2-D screen space clipping window
*/
template <class Sample>
void
PolygonScanConverter<Sample>::scanFlat(Sample *samplesRef, int stride, Sample value, const ScreenPolygon *pRef, const RasterRectangle2D *winRef)
{
    int i;
    int ri;
    int ry;
    double lSx = 0.0; // Left and right edge positions, and their changes with y
    double rSx = 0.0;
    double dlSx = 0.0;
    double drSx = 0.0;

    double yMin = Double::MAX_VALUE;
    int top = -1;
    for ( i = 0; i < pRef->getNumberOfVertices(); i++ ) {
        // Find top vertex (y positions down)
        if ( pRef->getVertex(i).getSy() < yMin ) {
            yMin = pRef->getVertex(i).getSy();
            top = i;
        }
    }

    int li = ri = top; // Left and right vertex indices
    int rem = pRef->getNumberOfVertices(); // Number of vertices remaining
    int y = (int)(Math::ceil(yMin - 0.5)); // Current scan line
    int ly = ry = y - 1; // Lower end of left & right edges

    while ( rem > 0 ) {
        // Scan in y, activating new edges on left & right
        // as scan line passes over new vertices

        while ( ly <= y && rem > 0 ) {
            // Advance left edge?
            rem--;
            i = li - 1; // Step ccw down left side
            if ( i < 0 ) {
                i = pRef->getNumberOfVertices() - 1;
            }
            PolygonScanConverter<Sample>::incrementalizeYFlat(pRef->getVertex(li), pRef->getVertex(i), y, lSx, dlSx);
            ly = (int)(Math::floor(pRef->getVertex(i).getSy() + 0.5));
            li = i;
        }
        while ( ry <= y && rem > 0 ) {
            // Advance right edge?
            rem--;
            i = ri + 1; // Step cw down right edge
            if ( i >= pRef->getNumberOfVertices() ) {
                i = 0;
            }
            PolygonScanConverter<Sample>::incrementalizeYFlat(pRef->getVertex(ri), pRef->getVertex(i), y, rSx, drSx);
            ry = (int)(Math::floor(pRef->getVertex(i).getSy() + .5));
            ri = i;
        }

        while ( y < ly && y < ry ) {
            // Do scan lines till end of l or r edge
            if ( y >= winRef->getMinY() && y <= winRef->getMaxY() ) {
                if ( lSx <= rSx ) {
                    PolygonScanConverter<Sample>::scanlineFlat(samplesRef, stride, value, y, lSx, rSx, winRef);
                } else {
                    PolygonScanConverter<Sample>::scanlineFlat(samplesRef, stride, value, y, rSx, lSx, winRef);
                }
            }
            y++;
            // Interpolate only sx
            lSx += dlSx;
            rSx += drSx;
        }
    }
}
