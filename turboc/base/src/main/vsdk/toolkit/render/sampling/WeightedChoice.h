#ifndef __WEIGHTED_CHOICE__
#define __WEIGHTED_CHOICE__

#include "java/util/ArrayList.h"

/**
Random choice of one element of a list in proportion to its weight: a light
source by its emitted power or by its importance at a point, for example.
The elements are the ones of `add`, in order, from 0 on.
*/
class WeightedChoice {
  private:
    ArrayList<double> weights;
    double total;

  public:
    WeightedChoice();

    void clear();
    void add(double weight);

    int size() const { return (int)weights.size(); }
    double getWeight(int i) const { return weights.get(i); }
    double getTotal() const { return total; }

    /**
    @param inOutVariateRef uniform in [0, 1]; on return it holds a new uniform
    variate, that the caller can use to sample the chosen element
    @param outProbabilityRef of the chosen element
    @return the chosen element, or -1 (and nothing changes) if there is none
    */
    /// BORROW: `inOutVariateRef`, `outProbabilityRef`: valid during the call; never deleted here.
    int sample(double* inOutVariateRef, double* outProbabilityRef) const;
};

#endif
