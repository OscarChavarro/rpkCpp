package vsdk.toolkit.raycasting.stochasticRaytracing;

/**
Configuration class
*/
public class Seed {
    private final short[] seed;

    public Seed() {
        seed = new short[3];
    }

    public short[] GetSeed() {
        return seed;
    }

    public void SetSeed(Seed other) {
        short[] s = other.GetSeed();
        seed[0] = s[0];
        seed[1] = s[1];
        seed[2] = s[2];
    }

    public void SetSeed(short[] seed16v) {
        seed[0] = seed16v[0];
        seed[1] = seed16v[1];
        seed[2] = seed16v[2];
    }

    public void SetSeed(int s0, int s1, int s2) {
        seed[0] = (short)s0;
        seed[1] = (short)s1;
        seed[2] = (short)s2;
    }

    public void XORSeed(Seed xOrSeed) {
        short[] s = xOrSeed.GetSeed();
        seed[0] ^= s[0];
        seed[1] ^= s[1];
        seed[2] ^= s[2];
    }
}
