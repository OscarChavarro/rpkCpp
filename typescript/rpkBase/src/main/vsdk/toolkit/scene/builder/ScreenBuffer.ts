import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { ColorRgbMutable } from "@vitral/base/vsdk/toolkit/common/color/ColorRgbMutable";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Numeric } from "../../environment/geometry/elements/Numeric";
import { Vector2Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd";
import { ImageOutputTarget } from "../../render/ImageOutputTarget";
import { RGBImageFloatUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageFloatUncompressed";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { FileUncompressWrapper } from "../../io/wrapper/FileUncompressWrapper";
import { CameraRaySampler } from "@vitral/base/vsdk/toolkit/environment/camera/CameraRaySampler";
import { ToneMap } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMap";
import { ToneMappingContext } from "@vitral/base/vsdk/toolkit/common/color/toneMapping/ToneMappingContext";
import { SoftIds } from "../../render/SoftIds";

/**
Screen coordinates are taken on the plane at distance 1 from the eye: x to the
right and y downwards, from the center of the image. Pixel (nx, ny) counts
columns from the left and rows from the top, as the viewport positions of
CameraRaySampler.
*/
export class ScreenBuffer {
  private radiance: ColorRgbMutable[] | null;
  private rgbColor: ColorRgbMutable[] | null;
  private raySampler: CameraRaySampler;

  private synced: boolean;
  private factor: number;
  private addFactor: number;
  private rgbImage: boolean;
  private toneMapOptions: ToneMappingContext | null;

  private init(inRaySampler: CameraRaySampler | null, defaultRaySampler: CameraRaySampler | null): void {
    if (inRaySampler === null) {
      // Use the current camera
      inRaySampler = defaultRaySampler;
    }

    if (inRaySampler === null) {
      Logger.reportMessage(this, Logger.FATAL_ERROR, "ScreenBuffer::init", "Camera not set");
      return;
    }

    if ((this.radiance !== null)
      && (inRaySampler.getViewportXSize() !== this.raySampler.getViewportXSize()
        || inRaySampler.getViewportYSize() !== this.raySampler.getViewportYSize())) {
      this.rgbColor = null;
      this.radiance = null;
    }

    // The ray sampler is immutable: sharing it is the C++ copy
    this.raySampler = inRaySampler;

    if (this.radiance === null) {
      this.radiance = new Array<ColorRgbMutable>(this.getHRes() * this.getVRes());
      this.rgbColor = new Array<ColorRgbMutable>(this.getHRes() * this.getVRes());
      for (let i = 0; i < this.getHRes() * this.getVRes(); i++) {
        this.radiance[i] = new ColorRgbMutable();
        this.rgbColor[i] = new ColorRgbMutable();
        this.radiance[i]!.clear();
        this.rgbColor[i]!.clear();
      }
    }

    const black = new ColorRgbMutable(0.0, 0.0, 0.0);
    for (let i = 0; i < this.getHRes() * this.getVRes(); i++) {
      (this.radiance as ColorRgbMutable[])[i]!.setMonochrome(0.0);
      (this.rgbColor as ColorRgbMutable[])[i]!.set(black.getRed(), black.getGreen(), black.getBlue());
    }

    this.factor = 1.0;
    this.addFactor = 1.0;
    this.synced = true;
    this.rgbImage = false;
  }

  public constructor(inRaySampler: CameraRaySampler | null, defaultRaySampler: CameraRaySampler | null, inToneMapOptions: ToneMappingContext | null);
  public constructor(inRaySampler: CameraRaySampler | null, defaultRaySampler: CameraRaySampler | null);
  public constructor(inRaySampler: CameraRaySampler | null, defaultRaySampler: CameraRaySampler | null, inToneMapOptions: ToneMappingContext | null = null) {
    this.radiance = null;
    this.rgbColor = null;
    this.raySampler = (inRaySampler ?? defaultRaySampler)!;
    this.toneMapOptions = inToneMapOptions;
    this.init(inRaySampler, defaultRaySampler);
    this.synced = false;
    this.factor = 1.0;
    this.addFactor = 1.0;
    this.rgbImage = false;
  }

  public isRgbImage(): boolean {
    return this.rgbImage;
  }

  public copy(source: ScreenBuffer, defaultRaySampler: CameraRaySampler | null): void {
    this.init(source.raySampler, defaultRaySampler);
    this.rgbImage = source.isRgbImage();

    for (let i = 0; i < this.getHRes() * this.getVRes(); i++) {
      (this.radiance as ColorRgbMutable[])[i]!.set((source.radiance as ColorRgbMutable[])[i]!.getRed(), (source.radiance as ColorRgbMutable[])[i]!.getGreen(), (source.radiance as ColorRgbMutable[])[i]!.getBlue());
    }
    this.synced = false;
  }

  public merge(src1: ScreenBuffer, src2: ScreenBuffer, defaultRaySampler: CameraRaySampler | null): void {
    this.init(src1.raySampler, defaultRaySampler);
    this.rgbImage = src1.isRgbImage();

    if ((this.getHRes() !== src2.getHRes()) || (this.getVRes() !== src2.getVRes())) {
      Logger.reportMessage(this, Logger.ERROR, "ScreenBuffer::merge", "Incompatible screen buffer sources");
      return;
    }

    const n = this.getVRes() * this.getHRes();
    for (let i = 0; i < n; i++) {
      (this.radiance as ColorRgbMutable[])[i]!.add((src1.radiance as ColorRgbMutable[])[i]!, (src2.radiance as ColorRgbMutable[])[i]!);
    }
  }

  public add(x: number, y: number, inRadiance: ColorRgbMutable): void {
    const index = x + (this.getVRes() - y - 1) * this.getHRes();
    (this.radiance as ColorRgbMutable[])[index]!.addScaled((this.radiance as ColorRgbMutable[])[index]!, this.addFactor, inRadiance);
    this.synced = false;
  }

  public set(x: number, y: number, inRadiance: ColorRgbMutable): void {
    const index = x + (this.getVRes() - y - 1) * this.getHRes();
    (this.radiance as ColorRgbMutable[])[index]!.scaledCopy(this.addFactor, inRadiance);
    this.synced = false;
  }

  public get(x: number, y: number): ColorRgbMutable {
    const index = x + (this.getVRes() - y - 1) * this.getHRes();
    return (this.radiance as ColorRgbMutable[])[index]!;
  }

  public render(): void {
    if (!this.synced) {
      this.sync();
    }

    SoftIds.softRenderPixels(
      this.getHRes(),
      this.getVRes(),
      this.rgbColor as ColorRgbMutable[],
      this.requireToneMappingContext()
    );
  }

  private static javaIntCast(value: number): number {
    if (Number.isNaN(value)) {
      return 0;
    }
    if (value >= 2147483647.0) {
      return 2147483647;
    }
    if (value <= -2147483648.0) {
      return -2147483648;
    }
    return globalThis.Math.trunc(value);
  }

  public static gammaCorrect(rgb: ColorRgbMutable, gamma: number[]): void {
    rgb.setRed(gamma[0]! === 1.0 ? rgb.getRed() : globalThis.Math.pow(rgb.getRed(), 1.0 / gamma[0]!));
    rgb.setGreen(gamma[1]! === 1.0 ? rgb.getGreen() : globalThis.Math.pow(rgb.getGreen(), 1.0 / gamma[1]!));
    rgb.setBlue(gamma[2]! === 1.0 ? rgb.getBlue() : globalThis.Math.pow(rgb.getBlue(), 1.0 / gamma[2]!));
  }

  /**
  Writes the image on the target: the radiances themselves for a high dynamic
  range format, or else display RGB values (radiances tone mapped, then gamma
  corrected). The rows are written from the top of the image, the last row of
  this buffer.
  */
  public writeFile(target: ImageOutputTarget | null): void;
  public writeFile(fileName: string, outputStream: OutputStream | null, isPipe: number): void;
  public writeFile(fileName: string): void;
  public writeFile(
    targetOrFileName: ImageOutputTarget | string | null,
    outputStream?: OutputStream | null,
    isPipe?: number
  ): void {
    if (typeof targetOrFileName !== "string") {
      const target = targetOrFileName;
      if (target === null) {
        return;
      }

      if (!this.synced) {
        this.sync();
      }

      process.stderr.write(`Writing ${target.getDriverName()} file ... `);

      const width = this.getHRes();
      const height = this.getVRes();
      const radiance = this.radiance as ColorRgbMutable[];
      if (target.getFormat() === ImageOutputTarget.Format.RADIANCE_RGBE) {
        if (this.isRgbImage()) {
          process.stderr.write(`${target.getDriverName()} does not support display RGB output.\n`);
        }
        else {
          const image = new RGBImageFloatUncompressed();
          if (image.initNoFill(width, height)) {
            for (let row = 0; row < height; row++) {
              const i = height - 1 - row;
              for (let x = 0; x < width; x++) {
                const color = radiance[i * width + x]!;
                image.putPixel(x, row, color.getRed(), color.getGreen(), color.getBlue());
              }
            }
            target.writeRadianceImage(image);
          }
        }
      }
      else {
        const activeToneMapOptions = this.requireToneMappingContext();
        // For default radiance -> display RGB
        const gamma = [activeToneMapOptions.getGamma().getR(), activeToneMapOptions.getGamma().getG(), activeToneMapOptions.getGamma().getB()];
        const image = new RGBImageUncompressed();
        if (image.initNoFill(width, height)) {
          for (let row = 0; row < height; row++) {
            const i = height - 1 - row;
            for (let x = 0; x < width; x++) {
              const color = radiance[i * width + x]!;
              const displayRgb = new ColorRgbMutable(color.getRed(), color.getGreen(), color.getBlue());
              if (!this.isRgbImage()) {
                // Convert RGB radiance to display RGB
                displayRgb.setFromImmutable(ToneMap.radianceToRgb(color.toImmutable(), activeToneMapOptions));
              }
              ScreenBuffer.gammaCorrect(displayRgb, gamma);
              image.putPixel(
                x,
                row,
                ScreenBuffer.javaIntCast(displayRgb.getRed() * 255.0) & 0xFF,
                ScreenBuffer.javaIntCast(displayRgb.getGreen() * 255.0) & 0xFF,
                ScreenBuffer.javaIntCast(displayRgb.getBlue() * 255.0) & 0xFF
              );
            }
          }
          target.writeDisplayImage(image);
        }
      }

      process.stderr.write("done.\n");
      return;
    }

    const fileName = targetOrFileName;
    if (outputStream !== undefined) {
      if (outputStream === null) {
        return;
      }

      const target = ImageOutputTarget.create(fileName, outputStream, isPipe as number);
      this.writeFile(target);
      return;
    }

    const isPipeArray = [0];
    const localOutputStream = FileUncompressWrapper.openOutputStreamCompressWrapper(fileName, isPipeArray);
    if (localOutputStream === null) {
      return;
    }

    this.writeFile(fileName, localOutputStream, isPipeArray[0]!);
    FileUncompressWrapper.closeOutputStream(localOutputStream);
  }

  public renderScanline(y: number): void {
    y = this.getVRes() - y - 1;

    if (!this.synced) {
      this.syncLine(y);
    }

    const scanline = new Array<ColorRgbMutable>(this.getHRes());
    const rowStart = y * this.getHRes();
    for (let i = 0; i < this.getHRes(); i++) {
      scanline[i] = (this.rgbColor as ColorRgbMutable[])[rowStart + i]!;
    }
    SoftIds.softRenderPixels(this.getHRes(), 1, scanline, this.requireToneMappingContext());
  }

  public sync(): void {
    const tmpRad = new ColorRgbMutable();
    const activeToneMapOptions = this.requireToneMappingContext();

    for (let i = 0; i < this.getHRes() * this.getVRes(); i++) {
      tmpRad.scaledCopy(this.factor, (this.radiance as ColorRgbMutable[])[i]!);
      if (!this.isRgbImage()) {
        (this.rgbColor as ColorRgbMutable[])[i]!.setFromImmutable(ToneMap.radianceToRgb(tmpRad.toImmutable(), activeToneMapOptions));
      }
      else {
        tmpRad.set((this.rgbColor as ColorRgbMutable[])[i]!.getRed(), (this.rgbColor as ColorRgbMutable[])[i]!.getGreen(), (this.rgbColor as ColorRgbMutable[])[i]!.getBlue());
      }
    }

    this.synced = true;
  }

  protected syncLine(lineNumber: number): void {
    let tmpRad = new ColorRgbMutable();
    const activeToneMapOptions = this.requireToneMappingContext();

    for (let i = 0; i < this.getHRes(); i++) {
      const idx = lineNumber * this.getHRes() + i;
      tmpRad.scaledCopy(this.factor, (this.radiance as ColorRgbMutable[])[idx]!);
      if (!this.isRgbImage()) {
        (this.rgbColor as ColorRgbMutable[])[idx]!.setFromImmutable(ToneMap.radianceToRgb(tmpRad.toImmutable(), activeToneMapOptions));
      }
      else {
        tmpRad = (this.rgbColor as ColorRgbMutable[])[idx]!;
      }
    }
  }

  protected requireToneMappingContext(): ToneMappingContext {
    if (this.toneMapOptions === null) {
      Logger.reportMessage(this, Logger.FATAL_ERROR, "ScreenBuffer::requireToneMappingContext", "Tone mapping context not set");
    }
    return this.toneMapOptions as ToneMappingContext;
  }

  public setToneMappingContext(inToneMapOptions: ToneMappingContext): void {
    this.toneMapOptions = inToneMapOptions;
  }

  public getScreenXMin(): number {
    return -this.raySampler.getViewPlaneWidth() / 2.0;
  }

  public getScreenYMin(): number {
    return -this.raySampler.getViewPlaneHeight() / 2.0;
  }

  public getPixXSize(): number {
    return this.raySampler.getViewPlaneWidth() / this.getHRes();
  }

  public getPixYSize(): number {
    return this.raySampler.getViewPlaneHeight() / this.getVRes();
  }

  public getPixelPoint(nx: number, ny: number, xOffset: number, yOffset: number): Vector2Dd;
  public getPixelPoint(nx: number, ny: number): Vector2Dd;
  public getPixelPoint(nx: number, ny: number, xOffset = 0.5, yOffset = 0.5): Vector2Dd {
    return new Vector2Dd(
      this.getScreenXMin() + (nx + xOffset) * this.getPixXSize(),
      this.getScreenYMin() + (ny + yOffset) * this.getPixYSize()
    );
  }

  public getPixelCenter(nx: number, ny: number): Vector2Dd {
    return this.getPixelPoint(nx, ny, 0.5, 0.5);
  }

  public getNx(x: number): number {
    return globalThis.Math.floor((x - this.getScreenXMin()) / this.getPixXSize());
  }

  public getNy(y: number): number {
    return globalThis.Math.floor((y - this.getScreenYMin()) / this.getPixYSize());
  }

  public getPixel(x: number, y: number, nx: number[] | null, ny: number[] | null): void {
    if (nx !== null && nx.length > 0) {
      nx[0] = this.getNx(x);
    }
    if (ny !== null && ny.length > 0) {
      ny[0] = this.getNy(y);
    }
  }

  public getPixelVector(nx: number, ny: number, xOffset: number, yOffset: number): Vector3Dd;
  public getPixelVector(nx: number, ny: number): Vector3Dd;
  public getPixelVector(nx: number, ny: number, xOffset = 0.5, yOffset = 0.5): Vector3Dd {
    return this.raySampler.generateDirection(nx + xOffset, ny + yOffset);
  }

  public getRaySampler(): CameraRaySampler {
    return this.raySampler;
  }

  public getHRes(): number {
    return globalThis.Math.trunc(this.raySampler.getViewportXSize());
  }

  public getVRes(): number {
    return globalThis.Math.trunc(this.raySampler.getViewportYSize());
  }

  public static computeFluxToRadFactor(raySampler: CameraRaySampler, pixX: number, pixY: number, epsilon: number): number {
    const h = raySampler.getViewPlaneWidth() / raySampler.getViewportXSize();
    const v = raySampler.getViewPlaneHeight() / raySampler.getViewportYSize();

    // (pixX, pixY) indicate upper left
    let dir = raySampler.generateDirection(pixX + 0.5, pixY + 0.5);
    const distPixel2 = dir.lengthSquared();
    const distPixel = globalThis.Math.sqrt(distPixel2);
    dir = dir.multiplyByInverse(distPixel, epsilon);

    let factor = 1.0 / (h * v);
    factor *= distPixel2;
    factor /= globalThis.Math.pow(dir.dotProduct(raySampler.getFront()), 2);

    return factor;
  }

  public getScreenXMax(): number {
    return this.raySampler.getViewPlaneWidth() / 2.0;
  }

  public getScreenYMax(): number {
    return this.raySampler.getViewPlaneHeight() / 2.0;
  }

  public getBiLinear(x: number, y: number): ColorRgbMutable {
    const nx0v = [0];
    const ny0v = [0];
    let nx1: number;
    let ny1: number;
    let center: Vector2Dd;
    const color = new ColorRgbMutable();

    this.getPixel(x, y, nx0v, ny0v);
    const nx0 = nx0v[0]!;
    const ny0 = ny0v[0]!;
    center = this.getPixelCenter(nx0, ny0);

    x = (x - center.x()) / this.getPixXSize();
    y = (y - center.y()) / this.getPixYSize();

    if (x < 0) {
      x = -x;
      nx1 = globalThis.Math.max(nx0 - 1, 0);
    }
    else {
      nx1 = globalThis.Math.min(this.getHRes(), nx0 + 1);
    }

    if (y < 0) {
      y = -y;
      ny1 = globalThis.Math.max(ny0 - 1, 0);
    }
    else {
      ny1 = globalThis.Math.min(this.getVRes(), ny0 + 1);
    }

    const c0 = this.get(nx0, ny0);
    const c1 = this.get(nx1, ny0);
    const c2 = this.get(nx1, ny1);
    const c3 = this.get(nx0, ny1);

    color.interpolateBiLinear(c0, c1, c2, c3, x, y);
    return color;
  }

  public scaleRadiance(inFactor: number): void {
    for (let i = 0; i < this.getHRes() * this.getVRes(); i++) {
      (this.radiance as ColorRgbMutable[])[i]!.scale(inFactor);
    }
    this.synced = false;
  }

  public setAddScaleFactor(inFactor: number): void {
    this.addFactor = inFactor;
  }

  public setFactor(inFactor: number): void {
    this.factor = inFactor;
  }

  public setRgbImage(isRGB: boolean): void {
    this.rgbImage = isRGB;
  }
}
