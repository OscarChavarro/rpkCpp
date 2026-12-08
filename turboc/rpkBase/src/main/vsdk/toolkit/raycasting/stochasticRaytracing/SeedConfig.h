#ifndef __SEED_CONFIG__
#define __SEED_CONFIG__

#include <stdlib.h>

#include "vsdk/toolkit/raycasting/stochasticRaytracing/Seed.h"
#include "vsdk/toolkit/numericalAnalysis/pseudoRandomNumberGeneration/Rand48.h"

class SeedConfig {
  private:
    Seed *m_seeds;
    static Seed xOrSeed;

  public:
    SeedConfig();

    void
    clear();

    void
    init(int maxDepth);

    ~SeedConfig();

    // Saves the current seed and generates a new seeds based
    // on the current seed
    void
    save(int depth);

    // Restores seed for a certain depth
    void Restore(int depth);
};

inline
SeedConfig::SeedConfig() {
    xOrSeed.SetSeed(0xF0, 0x65, 0xDE);
    m_seeds = NULL;
}

inline void
SeedConfig::clear() {
    if ( m_seeds ) {
        delete[] m_seeds;
    }
}

inline void
SeedConfig::init(int maxDepth) {
    clear();
    m_seeds = new Seed[maxDepth];
}

inline
SeedConfig::~SeedConfig() {
    clear();
}

inline void
SeedConfig::save(int depth) {
    // Save the seed (supply dummy seed to seed48())
    m_seeds[depth].SetSeed(Rand48::seed48(m_seeds[depth].GetSeed()));

    //Generate a new seed, dependent on the current seed
    Seed tmpSeed = Seed();

    tmpSeed.SetSeed(m_seeds[depth]);
    // Fixed xor should do the trick. Note that you can not use
    // the random number generator itself to generate new seeds,
    // because the supplied random numbers *are* the (truncated) seeds
    tmpSeed.XORSeed(xOrSeed);
    // Set the new seed and drand48 once, to be sure
    Rand48::seed48(tmpSeed.GetSeed());
    Rand48::drand48();
}

inline void
SeedConfig::Restore(int depth) {
    Rand48::seed48(m_seeds[depth].GetSeed());
}

#endif
