export class ScreenIterateState {
  public lastTime: bigint;
  public cpuSeconds: number; // Time spent in the current screen iteration
  public pixelCount: number; // Pixels computed in the current screen iteration
  public wakeUp: number;

  public constructor() {
    this.lastTime = 0n;
    this.cpuSeconds = 0.0;
    this.pixelCount = 0;
    this.wakeUp = 0;
  }
}
