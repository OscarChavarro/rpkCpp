#ifndef __GALERKIN_ITERATION_METHOD__
#define __GALERKIN_ITERATION_METHOD__

/**
Reference:
[COHE1993] Cohen, M. Wallace, J. "Radiosity and Realistic Image Synthesis",
     Academic Press Professional, 1993.
*/

// See [COHE1993] section 5.3. The cpp port also has PARALLEL_JACOBI, Jacobi
// evaluated by several threads; the serial Turbo C++ port has JACOBI only
enum GalerkinIterationMethod {
    JACOBI,
    GAUSS_SEIDEL,
    SOUTH_WELL
};

#endif
