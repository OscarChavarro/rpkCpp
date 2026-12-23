#ifndef __GALERKIN_GEOMETRY_NODE_KIND__
#define __GALERKIN_GEOMETRY_NODE_KIND__

/**
The kind of a node of the GalerkinGeometryTable, which says how a visibility
test visits it:
- AGGREGATE: a group of other nodes; the ray is tested against its bounding
  box (when bounded) before its children
- FACE_SET: a list of faces; the ray is tested against its bounding box (when
  bounded) before its faces
- MESH: a list of faces, whose faces are tested directly, without a test
  against the bounding box

C++98 replacement for the cpp port's scoped enumeration over `char`: values
are accessed as `GalerkinGeometryNodeKind::VALUE` and objects convert
implicitly to the plain `Value` enum, so they can be compared and used in
`switch` statements; an object holds one `char`, as the cpp enumeration does.
*/
class GalerkinGeometryNodeKind {
  public:
    enum Value {
        AGGREGATE,
        FACE_SET,
        MESH
    };

    GalerkinGeometryNodeKind() : value((char)AGGREGATE) {}
    GalerkinGeometryNodeKind(Value inValue) : value((char)inValue) {}
    operator Value() const { return (Value)value; }

  private:
    char value;
};

#endif
