#ifndef __SHAFT_PLANE__
#define __SHAFT_PLANE__

// The plane normal[0] x + normal[1] y + normal[2] z + constantCoefficient = 0
class ShaftPlane {
  public:
    double normal[3];
    double constantCoefficient;
};

#endif
