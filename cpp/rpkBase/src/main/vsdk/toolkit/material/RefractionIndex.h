#ifndef __REFRACTION_INDEX__
#define __REFRACTION_INDEX__

/**
Complex refraction index. Immutable value.
*/
class RefractionIndex {
  private:
    double nr;
    double ni;

  public:
    RefractionIndex(double inNr, double inNi);

    double complexToGeometricRefractionIndex() const;

    double getNr() const;
    double getNi() const;
};

inline
RefractionIndex::RefractionIndex(const double inNr, const double inNi): nr(inNr), ni(inNi) {
}

inline double
RefractionIndex::getNr() const {
    return nr;
}

inline double
RefractionIndex::getNi() const {
    return ni;
}

#endif
