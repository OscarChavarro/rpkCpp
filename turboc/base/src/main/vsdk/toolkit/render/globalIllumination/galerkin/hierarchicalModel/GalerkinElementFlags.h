#ifndef __GALERKIN_ELEMENT_FLAGS__
#define __GALERKIN_ELEMENT_FLAGS__

/**
The bits of the flags of a GalerkinElement (GalerkinElement::getFlags), kept
in the flags column of the GalerkinElementTable.
*/
class GalerkinElementFlags {
  private:
    // Not instantiable: declared, not defined
    GalerkinElementFlags();

  public:
    enum Mask {
        // Set for a cluster element, clear for a surface element
        IS_CLUSTER_MASK = 0x01,
        // The element is, or contains, a surface emitting light spontaneously
        IS_LIGHT_SOURCE_MASK = 0x02,
        // Set when all the interactions of a top-level element have been created
        INTERACTIONS_CREATED_MASK = 0x04
    };
};

#endif
