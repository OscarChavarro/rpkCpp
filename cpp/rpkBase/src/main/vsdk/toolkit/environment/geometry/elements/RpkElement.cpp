#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"

#ifdef RAYTRACING_ENABLED
#endif

#include "vsdk/toolkit/environment/geometry/elements/RpkElement.h"

RpkElement::RpkElement():
    id(),
    selfEmittedRadiance(),
    diffuseReflectance(),
    radiance(),
    receivedRadiance(),
    unShotRadiance(),
    area(),
    className(),
    parent(),
    regularSubElements(),
    irregularSubElements(),
    transformToParent()
{
    flags = 0x00;
}

/**
Computes the transform relating a surface element to the toplevel element
in the patch hierarchy by concatenating the up-transforms of the element
and all parent elements. If the element is a toplevel element,
(Matrix4x4d *)nullptr is
returned and nothing is filled in in xf (no transform is necessary
to transform positions on the element to the corresponding point on the toplevel
element). In the other case, the composed transform is filled in in xf and
xf (pointer to the transform) is returned
*/
Matrix2x2 *
RpkElement::topTransform(Matrix2x2 *transform) const {
    // Top level element: no transform necessary to transform to top
    if ( !transformToParent ) {
        return nullptr;
    }

    const RpkElement *window = this;
    *transform = *window->transformToParent;
    do {
        window = window->parent;
        if ( window != nullptr && window->transformToParent != nullptr ) {
            *transform = window->transformToParent->multiply(*transform);
        }
    } while ( window != nullptr && window->transformToParent );

    return transform;
}

/**
Call traversalCallbackFunction for each leaf element of element
*/
void
RpkElement::traverseAllLeafElements(void (*traversalCallbackFunction)(RpkElement *) ) {
    for ( int i = 0; irregularSubElements != nullptr && i < irregularSubElements->size(); i++ ) {
        irregularSubElements->get(i)->traverseAllLeafElements(traversalCallbackFunction);
    }

    if ( regularSubElements != nullptr ) {
        for ( int i = 0; i < 4; i++ ) {
            regularSubElements[i]->traverseAllLeafElements(traversalCallbackFunction);
        }
    }

    if ( !irregularSubElements && !regularSubElements ) {
        traversalCallbackFunction(this);
    }
}

void
RpkElement::traverseClusterLeafElements(void (*traversalCallbackFunction)(RpkElement *)) {
    if ( isCluster() ) {
        for ( int i = 0; irregularSubElements != nullptr && i < irregularSubElements->size(); i++ ) {
            if ( irregularSubElements->get(i) != nullptr ) {
                irregularSubElements->get(i)->traverseClusterLeafElements(traversalCallbackFunction);
            }
        }
    } else if ( regularSubElements != nullptr ) {
        if ( regularSubElements != nullptr ) {
            for ( int i = 0; i < 4; i++ ) {
                if ( regularSubElements[i] != nullptr ) {
                    regularSubElements[i]->traverseClusterLeafElements(traversalCallbackFunction);
                }
            }
        }
    } else {
        traversalCallbackFunction(this);
    }
}

#ifdef RAYTRACING_ENABLED

/**
Returns true if elem is a leaf element
*/
bool
RpkElement::isLeaf() const {
    return regularSubElements == nullptr && (irregularSubElements == nullptr || irregularSubElements->size() == 0);
}

RpkElement *
RpkElement::childContainingElement(RpkElement *descendant) {
    while ( descendant != nullptr && descendant->parent != this ) {
        descendant = descendant->parent;
    }
    if ( descendant == nullptr ) {
        Logger::reportMessage("RpkElement", Logger::FATAL_ERROR, "RpkElement::childContainingElement", "descendant is not a descendant of parent");
    }
    return descendant;
}

/**
Returns true if there are children elements and false if top is nullptr or a leaf element
*/
bool
RpkElement::traverseAllChildren(void (*traversalCallbackFunction)(RpkElement *)) const {
    if ( isCluster() ) {
        for ( int i = 0; irregularSubElements != nullptr && i < irregularSubElements->size(); i++ ) {
            if ( irregularSubElements != nullptr ) {
                traversalCallbackFunction(irregularSubElements->get(i));
            }
        }
        return true;
    } else if ( regularSubElements ) {
        if ( regularSubElements != nullptr ) {
            for ( int i = 0; i < 4; i++ ) {
                if ( regularSubElements[i] != nullptr ) {
                    traversalCallbackFunction(regularSubElements[i]);
                }
            }
        }
        return true;
    } else {
        // Leaf element
        return false;
    }
}

#endif
