package vsdk.toolkit.scene.builder;

import java.io.OutputStream;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.wrapper.FileUncompressWrapper;
import vsdk.toolkit.media.image.RGBImageFloatUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.common.color.toneMapping.ToneMap;
import vsdk.toolkit.common.color.toneMapping.ToneMappingContext;
import vsdk.toolkit.render.ImageOutputTarget;
import vsdk.toolkit.render.SoftIds;

/**
Class for storing pixel radiance/fluxes
and an associated RGB framebuffer

12/10/99 : The screen buffer has now a camera variable that states
           from where the image is made. Several functions
           are provided to handle pixel double coordinates,
           pixel numbers and screen boundaries. These are
           derived from the camera variable

Screen coordinates are taken on the plane at distance 1 from the eye: x to the
right and y downwards, from the center of the image. Pixel (nx, ny) counts
columns from the left and rows from the top, as the viewport positions of
CameraRaySampler.
*/
public class ScreenBuffer {
    private ColorRgb[] radiance;
    private ColorRgb[] rgbColor;
    private CameraRaySampler raySampler;

    private boolean synced;
    private double factor;
    private double addFactor;
    private boolean rgbImage; // Indicates an RGB image ( = no radiance conversion!)
    private ToneMappingContext toneMapOptions;

    private void init(CameraRaySampler inRaySampler, CameraRaySampler defaultRaySampler) {
        if (inRaySampler == null) {
            // Use the current camera
            inRaySampler = defaultRaySampler;
        }

        if (inRaySampler == null) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "ScreenBuffer::init", "Camera not set");
            return;
        }

        if ((radiance != null) &&
            (inRaySampler.getViewportXSize() != raySampler.getViewportXSize() ||
             inRaySampler.getViewportYSize() != raySampler.getViewportYSize())) {
            rgbColor = null;
            radiance = null;
        }

        raySampler = inRaySampler;

        if (radiance == null) {
            radiance = new ColorRgb[getHRes() * getVRes()];
            rgbColor = new ColorRgb[getHRes() * getVRes()];
            for (int i = 0; i < getHRes() * getVRes(); i++) {
                radiance[i] = new ColorRgb();
                rgbColor[i] = new ColorRgb();
            }
        }

        // Clear
        ColorRgb black = new ColorRgb(0.0, 0.0, 0.0);
        for (int i = 0; i < getHRes() * getVRes(); i++) {
            radiance[i] = new ColorRgb(0.0, 0.0, 0.0);
            rgbColor[i] = new ColorRgb(black.getR(), black.getG(), black.getB());
        }

        factor = 1.0;
        addFactor = 1.0;
        synced = true;
        rgbImage = false;
    }

    /**
Constructor : make an screen buffer from a camera definition
*/
    public ScreenBuffer(CameraRaySampler inRaySampler, CameraRaySampler defaultRaySampler, ToneMappingContext inToneMapOptions) {
        radiance = null;
        rgbColor = null;
        raySampler = inRaySampler != null ? inRaySampler : defaultRaySampler;
        toneMapOptions = inToneMapOptions;
        init(inRaySampler, defaultRaySampler);
        synced = false;
        factor = 1.0;
        addFactor = 1.0;
        rgbImage = false;
    }

    public ScreenBuffer(CameraRaySampler inRaySampler, CameraRaySampler defaultRaySampler) {
        this(inRaySampler, defaultRaySampler, null);
    }

    public boolean isRgbImage() {
        return rgbImage;
    }

    /**
Copy dimensions and contents (radiance only) from source
*/
    public void copy(ScreenBuffer source, CameraRaySampler defaultRaySampler) {
        init(source.raySampler, defaultRaySampler);
        rgbImage = source.isRgbImage();

        // Now the resolution is ok.
        for (int i = 0; i < getHRes() * getVRes(); i++) {
            radiance[i] = new ColorRgb(source.radiance[i].getR(), source.radiance[i].getG(), source.radiance[i].getB());
        }
        synced = false;
    }

    /**
Merge (add) two screen buffers (radiance only) from src1 and src2
*/
    public void merge(ScreenBuffer src1, ScreenBuffer src2, CameraRaySampler defaultRaySampler) {
        init(src1.raySampler, defaultRaySampler);
        rgbImage = src1.isRgbImage();

        if ((getHRes() != src2.getHRes()) || (getVRes() != src2.getVRes())) {
            Logger.reportMessage(this, Logger.ERROR, "ScreenBuffer::merge", "Incompatible screen buffer sources");
            return;
        }

        int N = getVRes() * getHRes();

        for (int i = 0; i < N; i++) {
            radiance[i] = new ColorRgb(
                src1.radiance[i].getR() + src2.radiance[i].getR(),
                src1.radiance[i].getG() + src2.radiance[i].getG(),
                src1.radiance[i].getB() + src2.radiance[i].getB());
        }
    }

    public void add(int x, int y, ColorRgb inRadiance) {
        int index = x + (getVRes() - y - 1) * getHRes();

        radiance[index] = new ColorRgb(
            radiance[index].getR() + addFactor * inRadiance.getR(),
            radiance[index].getG() + addFactor * inRadiance.getG(),
            radiance[index].getB() + addFactor * inRadiance.getB());
        synced = false;
    }

    public void set(int x, int y, ColorRgb inRadiance) {
        int index = x + (getVRes() - y - 1) * getHRes();
        radiance[index] = new ColorRgb(
            addFactor * inRadiance.getR(),
            addFactor * inRadiance.getG(),
            addFactor * inRadiance.getB());
        synced = false;
    }

    public ColorRgb get(int x, int y) {
        int index = x + (getVRes() - y - 1) * getHRes();

        return radiance[index];
    }

    public void render() {
        if (!synced) {
            sync();
        }

        SoftIds.softRenderPixels(getHRes(), getVRes(), rgbColor, requireToneMappingContext());
    }

    public static ColorRgb gammaCorrect(ColorRgb rgb, final double[] gamma) {
        double r = gamma[0] == 1.0 ? rgb.getR() : Math.pow(rgb.getR(), 1.0 / gamma[0]);
        double g = gamma[1] == 1.0 ? rgb.getG() : Math.pow(rgb.getG(), 1.0 / gamma[1]);
        double b = gamma[2] == 1.0 ? rgb.getB() : Math.pow(rgb.getB(), 1.0 / gamma[2]);
        return new ColorRgb(r, g, b);
    }

    /**
    Writes the image on the target: the radiances themselves for a high dynamic
    range format, or else display RGB values (radiances tone mapped, then gamma
    corrected). The rows are written from the top of the image, the last row of
    this buffer.
    */
    public void writeFile(ImageOutputTarget target) {
        if (target == null) {
            return;
        }

        if (!synced) {
            sync();
        }

        System.err.printf("Writing %s file ... ", target.getDriverName());

        int width = getHRes();
        int height = getVRes();
        if (target.getFormat() == ImageOutputTarget.Format.RADIANCE_RGBE) {
            if (isRgbImage()) {
                System.err.printf("%s does not support display RGB output.\n", target.getDriverName());
            }
            else {
                RGBImageFloatUncompressed image = new RGBImageFloatUncompressed();
                if (image.initNoFill(width, height)) {
                    for (int row = 0; row < height; row++) {
                        int i = height - 1 - row;
                        for (int x = 0; x < width; x++) {
                            image.putPixel(x, row, radiance[i * width + x]);
                        }
                    }
                    target.writeRadianceImage(image);
                }
            }
        }
        else {
            ToneMappingContext activeToneMapOptions = requireToneMappingContext();
            // For default radiance -> display RGB
            double[] gamma = new double[] {
                activeToneMapOptions.getGamma().getR(),
                activeToneMapOptions.getGamma().getG(),
                activeToneMapOptions.getGamma().getB()};
            RGBImageUncompressed image = new RGBImageUncompressed();
            if (image.initNoFill(width, height)) {
                for (int row = 0; row < height; row++) {
                    int i = height - 1 - row;
                    for (int x = 0; x < width; x++) {
                        ColorRgb displayRgb = radiance[i * width + x];
                        if (!isRgbImage()) {
                            // Convert RGB radiance to display RGB
                            displayRgb = ToneMap.radianceToRgb(displayRgb, activeToneMapOptions);
                        }
                        displayRgb = gammaCorrect(displayRgb, gamma);
                        image.putPixel(
                            x,
                            row,
                            (byte)(int)(displayRgb.getR() * 255.0),
                            (byte)(int)(displayRgb.getG() * 255.0),
                            (byte)(int)(displayRgb.getB() * 255.0));
                    }
                }
                target.writeDisplayImage(image);
            }
        }

        System.err.printf("done.\n");
    }

    public void renderScanline(int y) {
        y = getVRes() - y - 1;

        if (!synced) {
            syncLine(y);
        }

        ColorRgb[] scanline = new ColorRgb[getHRes()];
        int rowStart = y * getHRes();
        for (int i = 0; i < getHRes(); i++) {
            scanline[i] = rgbColor[rowStart + i];
        }
        SoftIds.softRenderPixels(getHRes(), 1, scanline, requireToneMappingContext());
    }

    public void sync() {
        ColorRgb tmpRad = new ColorRgb();
        ToneMappingContext activeToneMapOptions = requireToneMappingContext();

        for (int i = 0; i < getHRes() * getVRes(); i++) {
            tmpRad = (new ColorRgb(radiance[i])).multiply(factor);
            if (!isRgbImage()) {
                rgbColor[i] = ToneMap.radianceToRgb(tmpRad, activeToneMapOptions);
            }
            else {
                tmpRad = new ColorRgb(rgbColor[i].getR(), rgbColor[i].getG(), rgbColor[i].getB());
            }
        }

        synced = true;
    }

    protected void syncLine(int lineNumber) {
        ColorRgb tmpRad = new ColorRgb();
        ToneMappingContext activeToneMapOptions = requireToneMappingContext();

        for (int i = 0; i < getHRes(); i++) {
            tmpRad = (new ColorRgb(radiance[lineNumber * getHRes() + i])).multiply(factor);
            if (!isRgbImage()) {
                rgbColor[lineNumber * getHRes() + i] = ToneMap.radianceToRgb(tmpRad, activeToneMapOptions);
            }
            else {
                tmpRad = new ColorRgb(rgbColor[lineNumber * getHRes() + i].getR(), rgbColor[lineNumber * getHRes() + i].getG(), rgbColor[lineNumber * getHRes() + i].getB());
            }
        }
    }

    protected ToneMappingContext requireToneMappingContext() {
        if (toneMapOptions == null) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "ScreenBuffer::requireToneMappingContext", "Tone mapping context not set");
        }
        return toneMapOptions;
    }

    public void setToneMappingContext(ToneMappingContext inToneMapOptions) {
        toneMapOptions = inToneMapOptions;
    }

    public double getScreenXMin() {
        return -raySampler.getViewPlaneWidth() / 2.0;
    }

    public double getScreenYMin() {
        return -raySampler.getViewPlaneHeight() / 2.0;
    }

    public double getPixXSize() {
        return raySampler.getViewPlaneWidth() / (double)getHRes();
    }

    public double getPixYSize() {
        return raySampler.getViewPlaneHeight() / (double)getVRes();
    }

    public Vector2Dd getPixelPoint(int nx, int ny, double xOffset, double yOffset) {
        return new Vector2Dd(
            getScreenXMin() + ((double)nx + xOffset) * getPixXSize(),
            getScreenYMin() + ((double)ny + yOffset) * getPixYSize());
    }

    public Vector2Dd getPixelPoint(int nx, int ny) {
        return getPixelPoint(nx, ny, 0.5, 0.5);
    }

    public Vector2Dd getPixelCenter(int nx, int ny) {
        return getPixelPoint(nx, ny, 0.5, 0.5);
    }

    public int getNx(double x) {
        return (int)Math.floor((x - getScreenXMin()) / getPixXSize());
    }

    public int getNy(double y) {
        return (int)Math.floor((y - getScreenYMin()) / getPixYSize());
    }

    public void getPixel(double x, double y, int[] nx, int[] ny) {
        if (nx != null && nx.length > 0) {
            nx[0] = getNx(x);
        }
        if (ny != null && ny.length > 0) {
            ny[0] = getNy(y);
        }
    }

    /**
Un-normalized vector pointing from the eye point to the
point with given fractional pixel coordinates
*/
    public Vector3Dd getPixelVector(int nx, int ny, double xOffset, double yOffset) {
        return raySampler.generateDirection((double)nx + xOffset, (double)ny + yOffset);
    }

    public Vector3Dd getPixelVector(int nx, int ny) {
        return getPixelVector(nx, ny, 0.5, 0.5);
    }

    /**
Screen resolution
*/
    public int getHRes() {
        return (int)raySampler.getViewportXSize();
    }

    public int getVRes() {
        return (int)raySampler.getViewportYSize();
    }

    public CameraRaySampler getRaySampler() {
        return raySampler;
    }

    public static double computeFluxToRadFactor(CameraRaySampler raySampler, int pixX, int pixY, double epsilon) {
        double h = raySampler.getViewPlaneWidth() / raySampler.getViewportXSize();
        double v = raySampler.getViewPlaneHeight() / raySampler.getViewportYSize();

        // (pixX, pixY) indicate upper left
        Vector3Dd dir = raySampler.generateDirection((double)pixX + 0.5, (double)pixY + 0.5);
        double distPixel2 = dir.lengthSquared();
        double distPixel = Math.sqrt(distPixel2);
        dir = dir.multiplyByInverse((double)distPixel, epsilon);

        double factor = 1.0 / (h * v);

        factor *= distPixel2; // r(eye->pixel)^2
        factor /= Math.pow(dir.dotProduct(raySampler.getFront()), 2);  // cos^2

        return (double)factor;
    }

    public double getScreenXMax() {
        return raySampler.getViewPlaneWidth() / 2.0;
    }

    public double getScreenYMax() {
        return raySampler.getViewPlaneHeight() / 2.0;
    }

    public ColorRgb getBiLinear(double x, double y) {
        int[] nx0v = new int[1];
        int[] ny0v = new int[1];
        int nx1;
        int ny1;
        Vector2Dd center;
        ColorRgb color = new ColorRgb();

        getPixel(x, y, nx0v, ny0v);
        int nx0 = nx0v[0];
        int ny0 = ny0v[0];
        center = getPixelCenter(nx0, ny0);

        x = (x - center.x()) / getPixXSize();
        y = (y - center.y()) / getPixYSize();

        if (x < 0) {
            // Point on left side of pixel center
            x = -x;
            nx1 = Math.max(nx0 - 1, 0);
        }
        else {
            nx1 = Math.min(getHRes(), nx0 + 1);
        }

        if (y < 0) {
            y = -y;
            ny1 = Math.max(ny0 - 1, 0);
        }
        else {
            ny1 = Math.min(getVRes(), ny0 + 1);
        }

        // u = 0 for nx0 and u = 1 for nx1, x in-between. Not that
        // nx0 and nx1 may be the same (at border of image). Same for ny

        ColorRgb c0 = get(nx0, ny0); // Separate vars, since interpolation is a macro...
        ColorRgb c1 = get(nx1, ny0); // u = 1
        ColorRgb c2 = get(nx1, ny1); // u = 1, v = 1
        ColorRgb c3 = get(nx0, ny1); // v = 1

        {
            final double cc = x * y;
            final double bb = x - cc;
            final double dd = y - cc;
            color = new ColorRgb(
                new ColorRgb(c0).getR() + bb * (new ColorRgb(c1).getR() - new ColorRgb(c0).getR()) + cc * (new ColorRgb(c2).getR() - new ColorRgb(c0).getR()) + dd * (new ColorRgb(c3).getR() - new ColorRgb(c0).getR()),
                new ColorRgb(c0).getG() + bb * (new ColorRgb(c1).getG() - new ColorRgb(c0).getG()) + cc * (new ColorRgb(c2).getG() - new ColorRgb(c0).getG()) + dd * (new ColorRgb(c3).getG() - new ColorRgb(c0).getG()),
                new ColorRgb(c0).getB() + bb * (new ColorRgb(c1).getB() - new ColorRgb(c0).getB()) + cc * (new ColorRgb(c2).getB() - new ColorRgb(c0).getB()) + dd * (new ColorRgb(c3).getB() - new ColorRgb(c0).getB()));
        }

        return new ColorRgb(color);
    }

    public void scaleRadiance(double inFactor) {
        for (int i = 0; i < getHRes() * getVRes(); i++) {
            radiance[i] = new ColorRgb(
                radiance[i].getR() * inFactor,
                radiance[i].getG() * inFactor,
                radiance[i].getB() * inFactor);
        }

        synced = false;
    }

    public void setAddScaleFactor(double inFactor) {
        addFactor = inFactor;
    }

    public void setFactor(double inFactor) {
        factor = inFactor;
    }

    public void setRgbImage(boolean isRGB) {
        rgbImage = isRGB;
    }

    public void writeFile(String fileName, OutputStream outputStream, int isPipe) {
        if (outputStream == null) {
            return;
        }

        ImageOutputTarget target = ImageOutputTarget.create(fileName, outputStream, isPipe);
        writeFile(target);
    }

    public void writeFile(String fileName) {
        int[] isPipe = new int[] {0};
        OutputStream outputStream = FileUncompressWrapper.openOutputStreamCompressWrapper(fileName, isPipe);
        if (outputStream == null) {
            return;
        }

        writeFile(fileName, outputStream, isPipe[0]);
        FileUncompressWrapper.closeOutputStream(outputStream);
    }
}
