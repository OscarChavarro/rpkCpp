/**
Class for doing multidimensional discrete sampling.
Grid values are doubles. Grid domain is [0,1]^dim
*/

#ifndef __SAMPLE_GRID_2_D__
#define __SAMPLE_GRID_2_D__

#include "vsdk/toolkit/common/VSDK.h"

class SampleGrid2D {
  private:
    int xSections;
    int ySections;
    double *values;
    double *ySums;  // Sum of y columns for faster sampling
    double totalSum; // Normalisation factor

    int valIndex(int i, int j) const;

  public:
    SampleGrid2D(int xSectionsParam, int ySectionsParam);

    void init(); // Reinitialise, keeping current number of sections

    // Add a contribution to a certain grid element
    void add(double x, double y, double value);

    // Ensure there are no zero value entries.
    // A small percentage of the totalPower is added to empty grid elements

    void EnsureNonZeroEntries();

    // Sample a point in a grid element. 'Random' values x and y get rescaled
    // so that they sample a uniform point in the selected grid element.
    // Note that their range is not [0,1] anymore, but smaller
    // probabilityDensityFunction for sampling this point is filled in.
    void sample(double *x, double *y, double *probabilityDensityFunction, double epsilon) const;
};

inline int
SampleGrid2D::valIndex(int i, int j) const {
    return i * ySections + j;
}

#endif
