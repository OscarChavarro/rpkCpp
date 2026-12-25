#ifndef __GALERKIN_DIRECT_POTENTIALS__
#define __GALERKIN_DIRECT_POTENTIALS__

#include "vsdk/toolkit/common/VSDK.h"

/**
The direct potential (importance received straight from the eye) of every
face of the GalerkinFaceTable, by face index, with the maximum direct
potential and the maximum direct importance (potential times area) of a face,
the reference values of the potential errors. An input of importance-driven
solves: the host computes the potentials from its camera and copies them here
before each iteration.

Data: written by the host between iterations, read by the solver.
*/
class GalerkinDirectPotentials {
  private:
    /// OWN: deleted in `GalerkinDirectPotentials::setNumberOfFaces`,
    /// `GalerkinDirectPotentials::~GalerkinDirectPotentials`.
    double *potentials; // Owned, numberOfFaces entries
    int numberOfFaces;
    double maximumPotential;
    double maximumImportance;

    // Not copyable: declared, not defined
    GalerkinDirectPotentials(const GalerkinDirectPotentials &);
    GalerkinDirectPotentials &operator=(const GalerkinDirectPotentials &);

  public:
    /** No faces, maximums zero */
    GalerkinDirectPotentials();
    ~GalerkinDirectPotentials();

    /** Makes room for inNumberOfFaces faces; a new size sets every potential to zero */
    void setNumberOfFaces(int inNumberOfFaces);
    int getNumberOfFaces() const;
    inline double get(int faceIndex) const;
    void set(int faceIndex, double potential);
    double getMaximumPotential() const;
    double getMaximumImportance() const;
    void setMaximums(double inMaximumPotential, double inMaximumImportance);
};

inline double
GalerkinDirectPotentials::get(const int faceIndex) const {
    return potentials[faceIndex];
}

#endif
