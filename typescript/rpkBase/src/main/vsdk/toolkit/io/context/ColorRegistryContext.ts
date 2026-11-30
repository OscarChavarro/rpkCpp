import { ColorContext } from "./ColorContext";

/**
Named MGF color contexts. The registry owns every named context (created by
create(), dropped by reset()) and the unnamed one; currentColor points to one
of them and never owns.
*/
export class ColorRegistryContext {
  private namedColors: Map<string, ColorContext>;
  private ownedColors: ColorContext[];
  public unNamedColorContext: ColorContext | null;
  public currentColor: ColorContext | null;

  public constructor() {
    this.namedColors = new Map<string, ColorContext>();
    this.ownedColors = [];
    this.unNamedColorContext = new ColorContext();
    this.currentColor = this.unNamedColorContext;
    this.unNamedColorContext.copy(ColorContext.DEFAULT_COLOR_CONTEXT);
  }

  public destroy(): void {
    this.deleteNamedColors();
    this.unNamedColorContext = null;
    this.currentColor = null;
  }

  private deleteNamedColors(): void {
    this.ownedColors.length = 0;
    this.namedColors.clear();
  }

  public find(name: string): ColorContext | null {
    return this.namedColors.get(name) ?? null;
  }

  public create(name: string): ColorContext {
    const color = new ColorContext();
    this.ownedColors.push(color);
    this.namedColors.set(name, color);
    return color;
  }

  public reset(): void {
    (this.unNamedColorContext as ColorContext).copy(ColorContext.DEFAULT_COLOR_CONTEXT);
    this.currentColor = this.unNamedColorContext;
    this.deleteNamedColors();
  }
}
