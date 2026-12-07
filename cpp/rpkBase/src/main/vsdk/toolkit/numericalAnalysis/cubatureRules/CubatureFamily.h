#ifndef __CUBATURE_FAMILY__
#define __CUBATURE_FAMILY__

/**
Family of a cubature rule:
- NON_PRODUCT: rules built for the domain as a whole, with few nodes for
  their degree (symmetric and minimal-node rules of [STRO1971], [COOL1993]).
- GAUSS_PRODUCT: tensor products of the 1D Gauss-Legendre rule [GAUS1815],
  one factor per axis; they exist for odd degrees only.
*/
enum class CubatureFamily {
    NON_PRODUCT,
    GAUSS_PRODUCT
};

#endif
