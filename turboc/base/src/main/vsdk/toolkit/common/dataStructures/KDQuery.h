#ifndef K_D_QUERY__
#define K_D_QUERY__

template<typename T>
class KDQuery {
  private:
    /// BORROW: coordinates in a local array of `KDTree::query`; valid during the query; never
    /// deleted here.
    const double *pointRef;
    int wantedN;
    int foundN;
    bool notFilled;
    /// BORROW: array of the caller of `KDTree::query`; valid during the query; never deleted here.
    T **resultsRef;
    /// BORROW: array of the caller of `KDTree::query`, or a local one of it; valid during the
    /// query; never deleted here.
    double *distancesRef;
    double maximumDistance;
    double sqrRadius;
    short excludeFlags;

  public:
    KDQuery(): pointRef(NULL), wantedN(0), foundN(0), notFilled(false), resultsRef(NULL),
        distancesRef(NULL), maximumDistance(0), sqrRadius(0), excludeFlags(0) {}

    /// BORROW (return): coordinates kept by `KDTree::query`; valid during the query; never deleted
    /// by the caller.
    const double *getPoint() const { return pointRef; }
    /// BORROW: `valueRef`: coordinates that must live during the query; never deleted here.
    void setPoint(const double *valueRef) { pointRef = valueRef; }
    int getWantedN() const { return wantedN; }
    void setWantedN(int value) { wantedN = value; }
    int getFoundN() const { return foundN; }
    void setFoundN(int value) { foundN = value; }
    bool isNotFilled() const { return notFilled; }
    void setNotFilled(bool value) { notFilled = value; }
    /// BORROW (return): array of the caller of `KDTree::query`; valid during the query; never
    /// deleted here.
    T **getResults() const { return resultsRef; }
    /// BORROW: `valueRef`: array that must live during the query; never deleted here.
    void setResults(T **valueRef) { resultsRef = valueRef; }
    /// BORROW (return): array of `KDTree::query` or of its caller; valid during the query; never
    /// deleted here.
    double *getDistances() const { return distancesRef; }
    /// BORROW: `valueRef`: array that must live during the query; never deleted here.
    void setDistances(double *valueRef) { distancesRef = valueRef; }
    double getMaximumDistance() const { return maximumDistance; }
    void setMaximumDistance(double value) { maximumDistance = value; }
    double getSqrRadius() const { return sqrRadius; }
    void setSqrRadius(double value) { sqrRadius = value; }
    short getExcludeFlags() const { return excludeFlags; }
    void setExcludeFlags(short value) { excludeFlags = value; }
};

#endif
