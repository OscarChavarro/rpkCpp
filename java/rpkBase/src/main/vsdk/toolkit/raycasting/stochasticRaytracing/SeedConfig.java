package vsdk.toolkit.raycasting.stochasticRaytracing;

import vsdk.toolkit.mathCore.numericalAnalysis.pseudoRandomNumberGeneration.Rand48;

public class SeedConfig {
    private Seed[] seeds;
    private static final Seed xOrSeed = new Seed();

    public SeedConfig() {
        xOrSeed.SetSeed(0xF0, 0x65, 0xDE);
        seeds = null;
    }

    public void
    clear() {
        seeds = null;
    }

    public void
    init(int maxDepth) {
        clear();
        seeds = new Seed[maxDepth];
        for (int i = 0; i < maxDepth; i++) {
            seeds[i] = new Seed();
        }
    }

    // Saves the current seed and generates a new seeds based
    // on the current seed
    public void
    save(int depth) {
        if (seeds == null || depth < 0 || depth >= seeds.length) {
            return;
        }

        // Save the seed (supply dummy seed to seed48())
        Seed current = seeds[depth];
        current.SetSeed(Rand48.seed48(current.GetSeed()));

        //Generate a new seed, dependent on the current seed
        Seed tmpSeed = new Seed();

        tmpSeed.SetSeed(current);
        // Fixed xor should do the trick. Note that you can not use
        // the random number generator itself to generate new seeds,
        // because the supplied random numbers *are* the (truncated) seeds
        tmpSeed.XORSeed(xOrSeed);

        // Set the new seed and drand48 once, to be sure
        Rand48.seed48(tmpSeed.GetSeed());
        Rand48.drand48();
    }

    // Restores seed for a certain depth
    public void Restore(int depth) {
        if (seeds == null || depth < 0 || depth >= seeds.length) {
            return;
        }
        Rand48.seed48(seeds[depth].GetSeed());
    }
}
