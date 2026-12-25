#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/sampling/WeightedChoice.h"

WeightedChoice::WeightedChoice() : total(0.0)
{
}

void WeightedChoice::clear()
{
    weights.clear();
    total = 0.0;
}

void WeightedChoice::add(double weight)
{
    weights.add(weight);
    total += weight;
}

int WeightedChoice::sample(double* inOutVariateRef, double* outProbabilityRef) const
{
    const int n = size();
    if ( n == 0 ) {
        return -1;
    }
    const double target = *inOutVariateRef * total;
    int i = 0;
    double sum = weights.get(0);
    // The last element also takes the rounding error of the sums
    while ( target > sum && i + 1 < n ) {
        i++;
        sum += weights.get(i);
    }
    const double probability = weights.get(i) / total;
    *inOutVariateRef = (*inOutVariateRef - (sum - weights.get(i)) / total) / probability;
    *outProbabilityRef = probability;
    return i;
}
