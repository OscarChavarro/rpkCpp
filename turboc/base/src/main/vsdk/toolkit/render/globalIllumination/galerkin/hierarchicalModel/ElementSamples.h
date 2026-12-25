#ifndef __ELEMENT_SAMPLES__
#define __ELEMENT_SAMPLES__

class GalerkinElement;

/** Immutable count of the scratch buffer samples a top-level element covers */
class ElementSamples {
  private:
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    GalerkinElement *elementRef;
    int samples;

  public:
    ElementSamples();
    /// ARENA: `inElementRef`: element of the `GalerkinElementTable` of the state; deleted with its
    /// tree by the solver.
    ElementSamples(GalerkinElement *inElementRef, int inSamples);

    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    GalerkinElement *getElement() const;
    int getSamples() const;
};

inline
ElementSamples::ElementSamples() : elementRef(NULL), samples(0) {
}

inline
ElementSamples::ElementSamples(GalerkinElement *inElementRef, int inSamples) : elementRef(inElementRef), samples(inSamples) {
}

inline GalerkinElement *
ElementSamples::getElement() const {
    return elementRef;
}

inline int
ElementSamples::getSamples() const {
    return samples;
}

#endif
