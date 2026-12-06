package vsdk.toolkit.raycasting.raytracing;

public class ScreenIterateState {
    public long lastTime;
    public double cpuSeconds; // Time spent in the current screen iteration
    public long pixelCount; // Pixels computed in the current screen iteration
    public byte wakeUp;

    public ScreenIterateState() {
    }
}
