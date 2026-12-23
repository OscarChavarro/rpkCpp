#ifndef CGAL_HANDLE_PAIR_H
#define CGAL_HANDLE_PAIR_H

#include "vsdk/toolkit/common/VSDK.h"

// Edge of a triangulation, as one of its two faces and the index in it of the
// vertex that is opposite to the edge, or as its two vertices.
template <class First, class Second>
class _HandlePair
{
public:
  First first;
  Second second;

  _HandlePair() : first(0), second(0) {}
  _HandlePair(const First& f, const Second& s) : first(f), second(s) {}

  BOOLEAN operator==(const _HandlePair& other) const
  {
    return first == other.first && second == other.second;
  }

  BOOLEAN operator!=(const _HandlePair& other) const { return !(*this == other); }
};

#endif // CGAL_HANDLE_PAIR_H
