#ifndef __DIRECT_POTENTIAL_TABLE__
#define __DIRECT_POTENTIAL_TABLE__

/**
Direct potential (importance received straight from the eye) of every face of
a scene, indexed by the dense face index (Patch::getFaceIndex()). All values
start at zero; Potential::updateDirectPotential rewrites them whenever the view
changes, and the importance-driven solvers read them. Owned by the scene.

With the table, Potential::updateDirectPotential records its maximum direct
potential and the maximum direct importance (potential times area) of a face,
which the Galerkin solver takes as reference values for its potential errors.
*/
class DirectPotentialTable {
  private:
    double *potentials;
    const int numberOfFaces;
    double maximumPotential;
    double maximumImportance;

    // Not copyable: declared, not defined
    DirectPotentialTable(const DirectPotentialTable &);
    DirectPotentialTable &operator=(const DirectPotentialTable &);

  public:
    explicit DirectPotentialTable(int inNumberOfFaces);
    ~DirectPotentialTable();

    int getNumberOfFaces() const;
    double get(int faceIndex) const;
    void set(int faceIndex, double potential);

    double getMaximumPotential() const;
    double getMaximumImportance() const;
    void setMaximums(double inMaximumPotential, double inMaximumImportance);
};

inline double
DirectPotentialTable::getMaximumPotential() const {
    return maximumPotential;
}

inline double
DirectPotentialTable::getMaximumImportance() const {
    return maximumImportance;
}

inline int
DirectPotentialTable::getNumberOfFaces() const {
    return numberOfFaces;
}

inline double
DirectPotentialTable::get(const int faceIndex) const {
    return potentials[faceIndex];
}

inline void
DirectPotentialTable::set(const int faceIndex, const double potential) {
    potentials[faceIndex] = potential;
}

#endif
