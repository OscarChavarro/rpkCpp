export class TransformArrayContext {
  public i: number; // Current count
  public n: number; // Current maximum
  public arg: string; // String argument value

  public constructor() {
    this.i = 0;
    this.n = 0;
    this.arg = "";
  }
}
