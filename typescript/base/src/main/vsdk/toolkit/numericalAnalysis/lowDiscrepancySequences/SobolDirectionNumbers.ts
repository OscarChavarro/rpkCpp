/**
Primitive polynomials and initial direction numbers of a Sobol' sequence:
- RENDERPARK: the set RenderPark always used. Coordinates 1 to 5 use the
  polynomials x + 1, x^2 + x + 1, x^3 + x + 1, x^4 + x + 1 and x^5 + x^2 + 1,
  with every initial value m_k equal to 1.
- BRATLEY_FOX_JOE_KUO: the set of ACM TOMS Algorithm 659 [BRAT1988], from
  Sobol' and Levitan: coordinate 1 has every m_k equal to 1, and coordinates
  2 to 5 use the polynomials x + 1, x^2 + x + 1, x^3 + x + 1, x^3 + x^2 + 1
  with their tabulated initial values. [JOE2003] keeps these polynomials and,
  up to 20 dimensions, these initial values, so for the 5 dimensions offered
  here the Bratley-Fox and the Joe-Kuo (2003) sets are the same.

Port of the cpp `enum class SobolDirectionNumbers`, as a numeric enum with
the same members and underlying values.
*/
export enum SobolDirectionNumbers {
    RENDERPARK,
    BRATLEY_FOX_JOE_KUO,
}
