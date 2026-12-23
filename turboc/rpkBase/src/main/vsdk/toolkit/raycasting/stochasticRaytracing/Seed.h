#ifndef __SEED__
#define __SEED__

#include "vsdk/toolkit/common/VSDK.h"

/**
Configuration class
*/
class Seed {
  private:
    unsigned short seed[3];

  public:
    unsigned short *GetSeed();

    void SetSeed(Seed other);

    void SetSeed(const unsigned short seed16v[3]);

    void SetSeed(unsigned short s0, unsigned short s1, unsigned short s2);

    void XORSeed(Seed xOrSeed);
};

inline unsigned short *
Seed::GetSeed() {
    return seed;
}

inline void
Seed::SetSeed(Seed other) {
    const unsigned short *s = other.GetSeed();
    seed[0] = s[0];
    seed[1] = s[1];
    seed[2] = s[2];
}

inline void
Seed::SetSeed(const unsigned short seed16v[3]) {
    seed[0] = seed16v[0];
    seed[1] = seed16v[1];
    seed[2] = seed16v[2];
}

inline void
Seed::SetSeed(unsigned short s0, unsigned short s1, unsigned short s2) {
    seed[0] = s0;
    seed[1] = s1;
    seed[2] = s2;
}

inline void
Seed::XORSeed(Seed xOrSeed) {
    const unsigned short *s = xOrSeed.GetSeed();
    seed[0] ^= s[0];
    seed[1] ^= s[1];
    seed[2] ^= s[2];
}

#endif
