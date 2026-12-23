#ifndef CGAL_HANDLE_MAP_H
#define CGAL_HANDLE_MAP_H

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

// Value for each one of the vertices, or of the faces, of a triangulation.
// They are in the order of the time stamps, that are consecutive numbers.
template <class Handle, class Value>
class _HandleMap
{
public:
  explicit _HandleMap(const Value& initial) : initialValue(initial) {}

  // The reference is valid until the next call.
  Value& get(Handle handle)
  {
    const long position = handle->getTimeStamp();
    while(values.size() <= position)
      values.add(initialValue);
    return values.get(position);
  }

  void clear() { values.clear(); }

private:
  ArrayList<Value> values;
  Value initialValue;
};

#endif // CGAL_HANDLE_MAP_H
