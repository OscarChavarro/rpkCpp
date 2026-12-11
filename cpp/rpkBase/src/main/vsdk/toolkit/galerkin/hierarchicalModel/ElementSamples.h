#ifndef __ELEMENT_SAMPLES__
#define __ELEMENT_SAMPLES__

class GalerkinElement;

/** Immutable count of the scratch buffer samples a top-level element covers */
class ElementSamples final {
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
ElementSamples::ElementSamples() : element(nullptr), samples(0) {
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
