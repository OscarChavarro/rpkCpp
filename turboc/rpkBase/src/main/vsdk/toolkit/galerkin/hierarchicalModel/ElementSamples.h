#ifndef __ELEMENT_SAMPLES__
#define __ELEMENT_SAMPLES__

#include <stddef.h>

class GalerkinElement;

/** Immutable count of the scratch buffer samples a top-level element covers */
class ElementSamples {
  private:
    GalerkinElement *element;
    int samples;

  public:
    ElementSamples();
    ElementSamples(GalerkinElement *inElement, int inSamples);

    GalerkinElement *getElement() const;
    int getSamples() const;
};

inline
ElementSamples::ElementSamples() : element(NULL), samples(0) {
}

inline
ElementSamples::ElementSamples(GalerkinElement *inElement, int inSamples) : element(inElement), samples(inSamples) {
}

inline GalerkinElement *
ElementSamples::getElement() const {
    return element;
}

inline int
ElementSamples::getSamples() const {
    return samples;
}

#endif
