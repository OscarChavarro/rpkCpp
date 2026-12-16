#ifndef __MGF_READER_CONFIGURATION__
#define __MGF_READER_CONFIGURATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
How the MGF reader turns a scene into builder calls: the settings an
application chooses, not given by the MGF file.
*/
class MgfReaderConfiguration {
  private:
    enum { DEFAULT_QUARTER_CIRCLE_DIVS = 4 };

    BOOLEAN singleSided;
    int lightQuarterCircleDivs;
    int reflectorQuarterCircleDivs;
    String initialMaterialName;
    BOOLEAN initialMaterialSided;
    BOOLEAN strict;

  public:
    MgfReaderConfiguration();

    /// Every material is one-sided, whatever its "sides" says
    BOOLEAN isSingleSided() const;
    void setSingleSided(BOOLEAN value);

    /// Segments of a quarter circle in the tessellation of sph, cyl, cone,
    /// ring and torus of an emitting material (a light). When they differ
    /// from the reflectors' ones the light keeps the power it has with
    /// those: its emittance is scaled by the area of its faces with the
    /// reflectors' divisions over the area of its own faces
    int getLightQuarterCircleDivs() const;
    void setLightQuarterCircleDivs(int value);

    /// Segments of a quarter circle in the tessellation of sph, cyl, cone,
    /// ring and torus of a material that does not emit (a reflector)
    int getReflectorQuarterCircleDivs() const;
    void setReflectorQuarterCircleDivs(int value);

    /// The material of the faces read before any "m" entity
    const String &getInitialMaterialName() const;
    BOOLEAN isInitialMaterialSided() const;
    void setInitialMaterial(const String &name, BOOLEAN sided);

    /// What the specification forbids and other readers accept is an error,
    /// not a warning: a "cxy" outside the spectral locus. Off by default
    BOOLEAN isStrict() const;
    void setStrict(BOOLEAN value);
};

#endif
