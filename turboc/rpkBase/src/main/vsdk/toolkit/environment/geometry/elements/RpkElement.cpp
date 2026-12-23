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
    className(ELEMENT_GALERKIN),
    parent(),
    regularSubElements(),
    irregularSubElements(),
    transformToParent()
{
    flags = 0x00;
    selfEmittedRadiance = ColorRgbMutable(0.0, 0.0, 0.0);
    diffuseReflectance = ColorRgbMutable(0.0, 0.0, 0.0);
}

/**
Computes the transform relating a surface element to the toplevel element
in the patch hierarchy by concatenating the up-transforms of the element
and all parent elements. If the element is a toplevel element,
(Matrix4x4d *)NULL is
returned and nothing is filled in in xf (no transform is necessary
to transform positions on the element to the corresponding point on the toplevel
element). In the other case, the composed transform is filled in in xf and
xf (pointer to the transform) is returned
*/
Matrix2x2 *
RpkElement::topTransform(Matrix2x2 *transform) const {
    // Top level element: no transform necessary to transform to top
    if ( !transformToParent ) {
        return NULL;
    }

    const RpkElement *window = this;
    *transform = *window->transformToParent;
    do {
        window = window->parent;
        if ( window != NULL && window->transformToParent != NULL ) {
            *transform = window->transformToParent->multiply(*transform);
        }
    } while ( window != NULL && window->transformToParent );

    return transform;
}

/**
Call traversalCallbackFunction for each leaf element of element
*/
void
RpkElement::traverseAllLeafElements(void (*traversalCallbackFunction)(RpkElement *) ) {
    for ( int i = 0; irregularSubElements != NULL && i < irregularSubElements->size(); i++ ) {
        irregularSubElements->get(i)->traverseAllLeafElements(traversalCallbackFunction);
    }

    if ( regularSubElements != NULL ) {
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
        for ( int i = 0; irregularSubElements != NULL && i < irregularSubElements->size(); i++ ) {
            if ( irregularSubElements->get(i) != NULL ) {
                irregularSubElements->get(i)->traverseClusterLeafElements(traversalCallbackFunction);
            }
        }
    } else if ( regularSubElements != NULL ) {
        if ( regularSubElements != NULL ) {
            for ( int i = 0; i < 4; i++ ) {
                if ( regularSubElements[i] != NULL ) {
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
    return regularSubElements == NULL && (irregularSubElements == NULL || irregularSubElements->size() == 0);
}

RpkElement *
RpkElement::childContainingElement(RpkElement *descendant) {
    while ( descendant != NULL && descendant->parent != this ) {
        descendant = descendant->parent;
    }
    if ( descendant == NULL ) {
        Logger::reportMessage("RpkElement", Logger::FATAL_ERROR, "RpkElement::childContainingElement", "descendant is not a descendant of parent");
    }
    return descendant;
}

/**
Returns true if there are children elements and false if top is NULL or a leaf element
*/
bool
RpkElement::traverseAllChildren(void (*traversalCallbackFunction)(RpkElement *)) const {
    if ( isCluster() ) {
        for ( int i = 0; irregularSubElements != NULL && i < irregularSubElements->size(); i++ ) {
            if ( irregularSubElements != NULL ) {
                traversalCallbackFunction(irregularSubElements->get(i));
            }
        }
        return true;
    } else if ( regularSubElements ) {
        if ( regularSubElements != NULL ) {
            for ( int i = 0; i < 4; i++ ) {
                if ( regularSubElements[i] != NULL ) {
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
