#ifndef __MGF_READER_CONFIGURATION__
#define __MGF_READER_CONFIGURATION__

#include "java/lang/String.h"

/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
class MgfReaderConfiguration {
  private:
    static constexpr int DEFAULT_QUARTER_CIRCLE_DIVISIONS = 4;

    bool singleSided;
    int quarterCircleDivisions;
    java::String initialMaterialName;
    bool initialMaterialSided;
    bool strict;

  public:
    MgfReaderConfiguration();

    /// Every material is one-sided, whatever its "sides" says
    bool isSingleSided() const;
    void setSingleSided(bool value);

    /// Segments of a quarter circle in the tessellation of sph, cyl, cone, ring and torus
    int getQuarterCircleDivisions() const;
    void setQuarterCircleDivisions(int value);

    /// The material of the faces read before any "m" entity
    const java::String &getInitialMaterialName() const;
    bool isInitialMaterialSided() const;
    void setInitialMaterial(const java::String &name, bool sided);

    /// What the specification forbids and other readers accept is an error,
    /// not a warning: a "cxy" outside the spectral locus. Off by default
    bool isStrict() const;
    void setStrict(bool value);
};

#endif
