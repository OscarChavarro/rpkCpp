#include "java/lang/Math.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformationSupport.h"

/**
Routines for 4x4 homogeneous, rigid-body transformations
*/

#include <cstdio>
#include <cstring>
#include <cstdlib>

#include "vsdk/toolkit/io/geometry/mgf/_MgfTokenValidator.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"

/**
Compute unique ID from matrix
*/
long
_MgfTransformationSupport::computeUniqueId(const Matrix4x4d *xfm) {
    static char shiftTab[64] = {
        15, 5, 11, 5, 6, 3, 9, 15,
        13, 2, 13, 5, 2, 12, 14, 11,
        11, 12, 12, 3, 2, 11, 8, 12,
        1, 12, 5, 4, 15, 9, 14, 5,
        13, 14, 2, 10, 10, 14, 12, 3,
        5, 5, 14, 6, 12, 11, 13, 9,
        12, 8, 1, 6, 5, 12, 7, 13,
        15, 8, 9, 2, 6, 11, 9, 11
    };
    long xid = 0;
    double values[4][4];

    for ( int row = 0; row < 4; row++ ) {
        for ( int col = 0; col < 4; col++ ) {
            values[row][col] = xfm->get(row, col);
        }
    }

    unsigned short words[sizeof(values) / sizeof(unsigned short)];
    memcpy(words, values, sizeof(values));

    // Compute unique transform id
    for ( long unsigned int i = 0; i < sizeof(words) / sizeof(unsigned short); i++ ) {
        xid ^= static_cast<long>(words[i] << shiftTab[i & 63]);
    }
    return xid;
}

double
_MgfTransformationSupport::d2r(double a) {
    return (M_PI / 180.0) * a;
}

/**
Check argument list against format string
*/
int
_MgfTransformationSupport::checkForBadArguments(const java::ArrayList<java::String> &av, int first, const char *fl) {
    // The arguments av[first], av[first + 1], ... against the format string
    const int ac = static_cast<int>(av.size()) - first;
    if ( fl == nullptr ) {
        // No arguments?
        fl = "";
    }
    for ( int formatIndex = 0; fl[formatIndex] != '\0'; formatIndex++ ) {
        const int argumentIndex = formatIndex + 1;
        if ( argumentIndex > ac ) {
            return -1;
        }
        const java::String &argument = av.get(first + formatIndex);
        switch ( fl[formatIndex] ) {
            case 'i': // Integer
                if ( !_MgfTokenValidator::isIntDelimited(argument.c_str(), " \t\r\n") ) {
                    return argumentIndex;
                }
                break;
            case 'f': // Float
                if ( !_MgfTokenValidator::isFloatDelimited(argument.c_str(), " \t\r\n") ) {
                    return argumentIndex;
                }
                break;
            default: // Bad call!
                return -1;
        }
    }
    return 0; // All's well
}

bool
_MgfTransformationSupport::checkArgument(int a, const char *l, const java::ArrayList<java::String> &av, int i) {
    if ( av.get(i).charAt(a) || checkForBadArguments(av, i + 1, l) ) {
        return false;
    }
    return true;
}

/**
Put out name for this instance
*/
int
_MgfTransformationSupport::transformName(const _MgfTransformArray *ap, _MgfReaderState *state) {
    // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
    java::ArrayList<java::String> objectEntity;
    objectEntity.add(_MgfEntity::name(_MgfEntity::OBJECT));
    if ( ap != nullptr ) {
        java::StringBuilder name;
        name.append('a');
        for ( int i = 0; i < ap->getNumberOfDimensions(); i++ ) {
            name.append(ap->getDimension(i).getCounterText());
            name.append('.');
        }
        objectEntity.add(name.toString());
    }
    return _MgfEntityControl::mgfHandle(objectEntity, state);
}

/**
Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
array has no size
*/
int
_MgfTransformationSupport::arrayDimensions(const java::ArrayList<java::String> &av) {
    int nDim = 0;
    for ( long i = 1; i < av.size(); i++ ) {
        if ( av.get(i).equals("-a") ) {
            if ( i + 1 >= av.size() ) {
                return -1;
            }
            nDim++;
            i++;
        }
    }
    return nDim;
}

/**
Allocate new transform structure for the "xf" entity av
*/
_MgfTransformContext *
_MgfTransformationSupport::newTransform(const java::ArrayList<java::String> &av, _MgfReaderState *state) {
    const int nDim = arrayDimensions(av);
    if ( nDim > _MgfTransformArray::TRANSFORM_MAXIMUM_DIMENSIONS ) {
        return nullptr;
    }

    java::ArrayList<java::String> arguments;
    arguments.ensureCapacity(av.size() - 1);
    for ( long i = 1; i < av.size(); i++ ) {
        arguments.add(av.get(i));
    }

    _MgfTransformArray *array = nullptr;
    if ( nDim != 0 ) {
        _MgfInput *input = state->getInputs().getCurrent();
        array = new _MgfTransformArray(input->getId(), input->getLineNumber());
        input->beginArray();
        for ( long i = 0; i < arguments.size(); i++ ) {
            if ( arguments.get(i).equals("-a") ) {
                i++;
                array->addDimension(static_cast<short>(strtol(arguments.get(i).c_str(), nullptr, 10)));
            }
        }
    }
    const short argumentCount = static_cast<short>(arguments.size() + _MgfTransformStack::argumentCountFor(state->getTransforms().getCurrent()));
    _MgfTransformContext *spec = new _MgfTransformContext(arguments, array, argumentCount);
    return spec;
}

/**
The arguments of an "xf" entity as they are applied: each array "-a n"
becomes the iteration "-i counter", with the current counter of the array
*/
java::ArrayList<java::String>
_MgfTransformationSupport::appliedArguments(const _MgfTransformContext *spec) {
    java::ArrayList<java::String> applied;
    const java::ArrayList<java::String> &arguments = spec->getArguments();
    applied.ensureCapacity(arguments.size());
    int dimension = 0;
    for ( long i = 0; i < arguments.size(); i++ ) {
        if ( arguments.get(i).equals("-a") ) {
            applied.add("-i");
            applied.add(spec->getArray()->getDimension(dimension++).getCounterText());
            i++;
        } else {
            applied.add(arguments.get(i));
        }
    }
    return applied;
}

/**
Transform a point by the current matrix
*/
void
_MgfTransformationSupport::mgfTransformPoint(Vector3Dd *v1, const Vector3Dd *v2, const _MgfReaderState *state) {
    if ( state->getTransforms().getCurrent() == nullptr) {
        *v1 = *v2;
        return;
    }
    *v1 = state->getTransforms().getCurrent()->getTransform().getTransformMatrix().transformPoint(*v2);
}

/**
Transform a vector using current matrix
*/
void
_MgfTransformationSupport::mgfTransformVector(Vector3Dd *v1, const Vector3Dd *v2, const _MgfReaderState *state) {
    if ( state->getTransforms().getCurrent() == nullptr) {
        *v1 = *v2;
        return;
    }
    *v1 = state->getTransforms().getCurrent()->getTransform().getTransformMatrix().transformDirection(*v2);
}

void
_MgfTransformationSupport::finish(int count, _MgfTransform *ret, const Matrix4x4d *transformMatrix, double scaTransform) {
    while ( count-- > 0 ) {
        ret->append(*transformMatrix, scaTransform);
    }
}

/**
Get transform specification
*/
int
_MgfTransformationSupport::xf(_MgfTransform *ret, const java::ArrayList<java::String> &av) {
    const int ac = static_cast<int>(av.size());
    *ret = _MgfTransform();

    int counter = 1;
    Matrix4x4d transformMatrix;
    transformMatrix = Matrix4x4d::identityMatrix();
    double scaTransform = 1.0;

    int i;
    double tmp;
    for ( i = 0; i < ac && av.get(i).charAt(0) == '-'; i++ ) {
        double m4[4][4] = {
            {1.0, 0.0, 0.0, 0.0},
            {0.0, 1.0, 0.0, 0.0},
            {0.0, 0.0, 1.0, 0.0},
            {0.0, 0.0, 0.0, 1.0}
        };

        switch ( av.get(i).charAt(1) ) {

            case 't':
                // Translate
                if ( !checkArgument(2, "fff", av, i) ) {
                    finish(counter, ret, &transformMatrix, scaTransform);
                    return i;
                }
                m4[3][0] = strtod(av.get(++i).c_str(), nullptr);
                m4[3][1] = strtod(av.get(++i).c_str(), nullptr);
                m4[3][2] = strtod(av.get(++i).c_str(), nullptr);
                break;

            case 'r':
                // Rotate
                switch ( av.get(i).charAt(2) ) {
                    case 'x':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = d2r(strtod(av.get(++i).c_str(), nullptr));
                        m4[1][1] = m4[2][2] = java::Math::cos(tmp);
                        m4[2][1] = -(m4[1][2] = java::Math::sin(tmp));
                        break;
                    case 'y':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = d2r(strtod(av.get(++i).c_str(), nullptr));
                        m4[0][0] = m4[2][2] = java::Math::cos(tmp);
                        m4[0][2] = -(m4[2][0] = java::Math::sin(tmp));
                        break;
                    case 'z':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = d2r(strtod(av.get(++i).c_str(), nullptr));
                        m4[0][0] = m4[1][1] = java::Math::cos(tmp);
                        m4[1][0] = -(m4[0][1] = java::Math::sin(tmp));
                        break;
                    default:
                        finish(counter, ret, &transformMatrix, scaTransform);
                        return i;
                }
                break;

            case 's':
                // Scale
                if ( !checkArgument(2, "f", av, i) ) {
                    finish(counter, ret, &transformMatrix, scaTransform);
                    return i;
                }
                tmp = strtod(av.get(i + 1).c_str(), nullptr);
                if ( tmp == 0.0 ) {
                    finish(counter, ret, &transformMatrix, scaTransform);
                    return i;
                }
                scaTransform *=
                m4[0][0] =
                m4[1][1] =
                m4[2][2] = tmp;
                i++;
                break;

            case 'm':
                // Mirror
                switch ( av.get(i).charAt(2) ) {
                    case 'x':
                        if ( !checkArgument(3, "", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        scaTransform *=
                        m4[0][0] = -1.0;
                        break;
                    case 'y':
                        if ( !checkArgument(3, "", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        scaTransform *=
                        m4[1][1] = -1.0;
                        break;
                    case 'z':
                        if ( !checkArgument(3, "", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        scaTransform *=
                        m4[2][2] = -1.0;
                        break;
                    default:
                        finish(counter, ret, &transformMatrix, scaTransform);
                        return i;
                }
                break;

            case 'i':
                // Iterate
                if ( !checkArgument(2, "i", av, i) ) {
                    finish(counter, ret, &transformMatrix, scaTransform);
                    return i;
                }
                while ( counter-- > 0 ) {
                    ret->append(transformMatrix, scaTransform);
                }
                counter = static_cast<int>(strtol(av.get(++i).c_str(), nullptr, 10));
                transformMatrix = Matrix4x4d::identityMatrix();
                scaTransform = 1.0;
                continue;

            default:
                finish(counter, ret, &transformMatrix, scaTransform);
                return i;

        }
        transformMatrix = transformMatrix.multiply(Matrix4x4d(m4));
    }

    finish(counter, ret, &transformMatrix, scaTransform);
    return i;
}


/**
Handle xf entity
*/
int
_MgfTransformationSupport::handleTransformationEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state) {
    const int ac = static_cast<int>(av.size());
    _MgfTransformStack &stack = state->getTransforms();
    _MgfTransformContext *spec;
    int n;

    if ( ac == 1 ) {
        // Something with existing transform
        spec = state->getTransforms().getCurrent();
        if ( spec == nullptr ) {
            return MgfError::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
        }
        n = -1;
        _MgfTransformArray *ap = spec->getArray();
        if ( ap != nullptr) {
            // check for iteration
            transformName(nullptr, state);
            n = ap->getNumberOfDimensions();
            while ( n-- ) {
                if ( ap->getDimension(n).advance() ) {
                    break;
                }
                ap->getDimension(n).restart();
            }
            if ( n >= 0 ) {
                if ( ap->getStartingInputId() != state->getInputs().getCurrent()->getId() ) {
                    return MgfError::MGF_ERROR_FILE_SEEK_ERROR;
                }
                int rv = state->getInputs().getCurrent()->rewindTo(ap->getStartingLineNumber());
                if ( rv != MgfError::MGF_OK ) {
                    return rv;
                }
                ap->getDimension(n).updateCounterText();
                transformName(ap, state);
            }
        }
        if ( n < 0 ) {
            // Pop transform
            if ( ap != nullptr && ap->getStartingInputId() == state->getInputs().getCurrent()->getId() ) {
                state->getInputs().getCurrent()->endArray();
            }
            stack.pop();
            return MgfError::MGF_OK;
        }
    } else {
        // Allocate transform
        if ( arrayDimensions(av) < 0 ) {
            return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        spec = newTransform(av, state);
        if ( spec == nullptr ) {
            return MgfError::MGF_ERROR_OUT_OF_MEMORY;
        }
        if ( spec->getArray() != nullptr) {
            transformName(spec->getArray(), state);
        }
        stack.push(spec);
    }

    // Translate new specification
    _MgfTransformContext *previous = spec->getPrevious();
    n = _MgfTransformStack::argumentCountFor(spec);
    n -= _MgfTransformStack::argumentCountFor(previous); // Incremental comp. is more eff.
    _MgfTransform transform;
    if ( xf(&transform, appliedArguments(spec)) != n ) {
        return MgfError::MGF_ERROR_ARGUMENT_TYPE;
    }

    // Check for vertex reversal
    bool reversed = transform.removeMirror();

    // Compute total transformation
    if ( previous != nullptr) {
        transform.append(previous->getTransform().getTransformMatrix(), previous->getTransform().getScaleFactor());
        reversed = reversed != previous->isReversed();
    }
    spec->setTransform(transform, reversed, computeUniqueId(&transform.getTransformMatrix())); // Compute unique ID
    return MgfError::MGF_OK;
}
