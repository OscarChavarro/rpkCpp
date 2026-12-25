#ifndef __SHAFT_PLANE__
#define __SHAFT_PLANE__

// The plane normal[0] x + normal[1] y + normal[2] z + constantCoefficient = 0
class ShaftPlane {
  private:
    double normal[3];
    double constantCoefficient;

  public:
    /// BORROW (return): array `normal`; never deleted by the caller.
    const double *getNormal() const { return normal; }
    /// BORROW (return): array `normal`; never deleted by the caller.
    double *getNormal() { return normal; }
    double getConstantCoefficient() const { return constantCoefficient; }
    void setConstantCoefficient(double value) { constantCoefficient = value; }
};

#endif
