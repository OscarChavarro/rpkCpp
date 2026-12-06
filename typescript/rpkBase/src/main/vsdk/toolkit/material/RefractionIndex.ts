/**
Complex refraction index. Immutable value.
*/
export class RefractionIndex {
  private readonly nr: number;
  private readonly ni: number;

  public constructor(inNr: number, inNi: number) {
    this.nr = inNr;
    this.ni = inNi;
  }

  /**
  Compute an approximate geometric IOR from a complex IOR (cfr. Gr.Gems II, p289)
  */
  public complexToGeometricRefractionIndex(): number {
    let f1 = (this.nr - 1.0);
    f1 = f1 * f1 + this.ni * this.ni;

    let f2 = (this.nr + 1.0);
    f2 = f2 * f2 + this.ni * this.ni;

    const sqrtF = globalThis.Math.sqrt(f1 / f2);
    return (1.0 + sqrtF) / (1.0 - sqrtF);
  }

  public getNr(): number {
    return this.nr;
  }

  public getNi(): number {
    return this.ni;
  }
}
