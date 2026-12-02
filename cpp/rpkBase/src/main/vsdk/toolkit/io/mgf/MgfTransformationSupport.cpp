#include "java/lang/Math.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/Formatter.h"
#include "vsdk/toolkit/io/mgf/MgfTransformationSupport.h"

/**
Routines for 4x4 homogeneous, rigid-body transformations
*/

#include <cstring>
#include <cstdlib>

#include "java/lang/Character.h"
#include "vsdk/toolkit/io/context/TokenValidationContext.h"
#include "vsdk/toolkit/io/mgf/MgfEntityControl.h"

/**
Compute unique ID from matrix
*/
long
MgfTransformationSupport::computeUniqueId(const Matrix4x4d *xfm) {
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
MgfTransformationSupport::d2r(double a) {
    return (M_PI / 180.0) * a;
}

/**
Check argument list against format string
*/
int
MgfTransformationSupport::checkForBadArguments(const java::ArrayList<java::String> &av, int first, const char *fl) {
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
            case 's': // String
                if ( argument.charAt(0) == '\0' || java::Character::isSpace(argument.charAt(0)) ) {
                    return argumentIndex;
                }
                break;
            case 'i': // Integer
                if ( !TokenValidationContext::isIntDelimited(argument.c_str(), " \t\r\n") ) {
                    return argumentIndex;
                }
                break;
            case 'f': // Float
                if ( !TokenValidationContext::isFloatDelimited(argument.c_str(), " \t\r\n") ) {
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
MgfTransformationSupport::checkArgument(int a, const char *l, const java::ArrayList<java::String> &av, int i) {
    if ( av.get(i).charAt(a) || checkForBadArguments(av, i + 1, l) ) {
        return false;
    }
    return true;
}

/**
Put out name for this instance
*/
int
MgfTransformationSupport::transformName(const TransformSequenceContext *ap, ParseRuntimeContext *context) {
    // Entity "o" (end of the instance) or "o aI.J." (start of instance I, J)
    java::ArrayList<java::String> objectEntity;
    objectEntity.add(context->entityNames[EntityTypeContext::OBJECT]);
    if ( ap != nullptr ) {
        java::StringBuilder name;
        name.append('a');
        for ( int i = 0; i < ap->numberOfDimensions; i++ ) {
            name.append(ap->transformArguments[i].arg);
            name.append('.');
        }
        objectEntity.add(name.toString());
    }
    return MgfEntityControl::mgfHandle(EntityTypeContext::OBJECT, objectEntity, context);
}

/**
Number of arrays "-a n" in the arguments of an "xf" entity, or -1 when an
array has no size
*/
int
MgfTransformationSupport::arrayDimensions(const java::ArrayList<java::String> &av) {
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
TransformStackContext *
MgfTransformationSupport::newTransform(const java::ArrayList<java::String> &av, ParseRuntimeContext *context) {
    const int nDim = arrayDimensions(av);
    if ( nDim > TransformSequenceContext::TRANSFORM_MAXIMUM_DIMENSIONS ) {
        return nullptr;
    }

    TransformStackContext *spec = new TransformStackContext();
    spec->arguments.ensureCapacity(av.size() - 1);
    for ( long i = 1; i < av.size(); i++ ) {
        spec->arguments.add(av.get(i));
    }

    if ( nDim != 0 ) {
        TransformSequenceContext *array = new TransformSequenceContext;
        spec->transformationArray = array;
        MgfEntityControl::mgfGetFilePosition(&array->startingPosition, context);
        array->numberOfDimensions = 0;
        for ( long i = 0; i < spec->arguments.size(); i++ ) {
            if ( spec->arguments.get(i).equals("-a") ) {
                i++;
                TransformArrayContext &dimension = array->transformArguments[array->numberOfDimensions++];
                strcpy(dimension.arg, "0");
                dimension.i = 0;
                dimension.n = static_cast<short>(strtol(spec->arguments.get(i).c_str(), nullptr, 10));
            }
        }
    } else {
        spec->transformationArray = nullptr;
    }
    spec->xac = static_cast<short>(spec->arguments.size() + context->transformStack.argumentCountFor(context->transformContext));
    return spec;
}

/**
The arguments of an "xf" entity as they are applied: each array "-a n"
becomes the iteration "-i counter", with the current counter of the array
*/
java::ArrayList<java::String>
MgfTransformationSupport::appliedArguments(const TransformStackContext *spec) {
    java::ArrayList<java::String> applied;
    applied.ensureCapacity(spec->arguments.size());
    int dimension = 0;
    for ( long i = 0; i < spec->arguments.size(); i++ ) {
        if ( spec->arguments.get(i).equals("-a") ) {
            applied.add("-i");
            applied.add(spec->transformationArray->transformArguments[dimension++].arg);
            i++;
        } else {
            applied.add(spec->arguments.get(i));
        }
    }
    return applied;
}

/**
Transform a point by the current matrix
*/
void
MgfTransformationSupport::mgfTransformPoint(Vector3Dd *v1, const Vector3Dd *v2, const ParseRuntimeContext *context) {
    if ( context->transformContext == nullptr) {
        *v1 = *v2;
        return;
    }
    *v1 = context->transformContext->xf.transformMatrix.transformPoint(*v2);
}

/**
Transform a vector using current matrix
*/
void
MgfTransformationSupport::mgfTransformVector(Vector3Dd *v1, const Vector3Dd *v2, const ParseRuntimeContext *context) {
    if ( context->transformContext == nullptr) {
        *v1 = *v2;
        return;
    }
    *v1 = context->transformContext->xf.transformMatrix.transformDirection(*v2);
}

void
MgfTransformationSupport::finish(int count, TransformContext *ret, const Matrix4x4d *transformMatrix, double scaTransform) {
    while ( count-- > 0 ) {
        ret->transformMatrix = ret->transformMatrix.multiply(*transformMatrix);
        ret->scaleFactor *= scaTransform;
    }
}

/**
Get transform specification
*/
int
MgfTransformationSupport::xf(TransformContext *ret, const java::ArrayList<java::String> &av) {
    const int ac = static_cast<int>(av.size());
    ret->transformMatrix = Matrix4x4d::identityMatrix();
    ret->scaleFactor = 1.0;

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
                    default: {
                        if ( !checkArgument(2, "ffff", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        double x = strtod(av.get(++i).c_str(), nullptr);
                        double y = strtod(av.get(++i).c_str(), nullptr);
                        double z = strtod(av.get(++i).c_str(), nullptr);
                        double a = static_cast<double>(d2r(strtod(av.get(++i).c_str(), nullptr)));
                        double s = java::Math::sqrt(x * x + y * y + z * z);
                        x /= s;
                        y /= s;
                        z /= s;
                        double c = java::Math::cos(a);
                        s = java::Math::sin(a);
                        double t = 1 - c;
                        m4[0][0] = t * x * x + c;
                        m4[1][1] = t * y * y + c;
                        m4[2][2] = t * z * z + c;
                        double A = t * x * y;
                        double B = s * z;
                        m4[0][1] = A + B;
                        m4[1][0] = A - B;
                        A = t * x * z;
                        B = s * y;
                        m4[0][2] = A - B;
                        m4[2][0] = A + B;
                        A = t * y * z;
                        B = s * x;
                        m4[1][2] = A + B;
                        m4[2][1] = A - B;
                    }
                }
                break;

            case 's':
                // Scale
                switch ( av.get(i).charAt(2) ) {
                    case 'x':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = strtod(av.get(i + 1).c_str(), nullptr);
                        if ( tmp == 0.0 ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        m4[0][0] = tmp;
                        break;
                    case 'y':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = strtod(av.get(i + 1).c_str(), nullptr);
                        if ( tmp == 0.0 ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        m4[1][1] = tmp;
                        break;
                    case 'z':
                        if ( !checkArgument(3, "f", av, i) ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        tmp = strtod(av.get(i + 1).c_str(), nullptr);
                        if ( tmp == 0.0 ) {
                            finish(counter, ret, &transformMatrix, scaTransform);
                            return i;
                        }
                        m4[2][2] = tmp;
                        break;
                    default:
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
                        break;
                }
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
                    ret->transformMatrix = ret->transformMatrix.multiply(transformMatrix);
                    ret->scaleFactor *= scaTransform;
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
MgfTransformationSupport::handleTransformationEntity(const java::ArrayList<java::String> &av, ParseRuntimeContext *context) {
    const int ac = static_cast<int>(av.size());
    TransformScopeContext &stack = context->transformStack;
    TransformStackContext *spec;
    int n;

    if ( ac == 1 ) {
        // Something with existing transform
        spec = context->transformContext;
        if ( spec == nullptr ) {
            return ParseErrorContext::MGF_ERROR_UNMATCHED_CONTEXT_CLOSE;
        }
        n = -1;
        if ( spec->transformationArray != nullptr) {
            // check for iteration
            TransformSequenceContext *ap = spec->transformationArray;

            transformName(nullptr, context);
            n = ap->numberOfDimensions;
            while ( n-- ) {
                if ( ++ap->transformArguments[n].i < ap->transformArguments[n].n ) {
                    break;
                }
                strcpy(ap->transformArguments[n].arg, "0");
                ap->transformArguments[n].i = 0;
            }
            if ( n >= 0 ) {
                int rv = MgfEntityControl::mgfGoToFilePosition(&ap->startingPosition, context);
                if ( rv != ParseErrorContext::MGF_OK ) {
                    return rv;
                }
                java::Formatter::format(ap->transformArguments[n].arg, 8, "%d", ap->transformArguments[n].i);
                transformName(ap, context);
            }
        }
        if ( n < 0 ) {
            // Pop transform
            context->transformContext = spec->prev;
            stack.freeTransformContext(spec);
            return ParseErrorContext::MGF_OK;
        }
    } else {
        // Allocate transform
        if ( arrayDimensions(av) < 0 ) {
            return ParseErrorContext::MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        spec = newTransform(av, context);
        if ( spec == nullptr ) {
            return ParseErrorContext::MGF_ERROR_OUT_OF_MEMORY;
        }
        if ( spec->transformationArray != nullptr) {
            transformName(spec->transformationArray, context);
        }
        spec->prev = context->transformContext; // Push onto stack
        context->transformContext = spec;
    }

    // Translate new specification
    n = stack.argumentCountFor(spec);
    n -= stack.argumentCountFor(spec->prev); // Incremental comp. is more eff.
    if ( xf(&spec->xf, appliedArguments(spec)) != n ) {
        return ParseErrorContext::MGF_ERROR_ARGUMENT_TYPE;
    }

    // Check for vertex reversal
    if ( (spec->rev = (spec->xf.scaleFactor < 0.0)) ) {
        spec->xf.scaleFactor = -spec->xf.scaleFactor;
    }

    // Compute total transformation
    if ( spec->prev != nullptr) {
        spec->xf.transformMatrix = spec->xf.transformMatrix.multiply(spec->prev->xf.transformMatrix);
        spec->xf.scaleFactor *= spec->prev->xf.scaleFactor;
        spec->rev = static_cast<short>(spec->rev ^ spec->prev->rev);
    }
    spec->xid = computeUniqueId(&spec->xf.transformMatrix); // Compute unique ID
    return ParseErrorContext::MGF_OK;
}

void
MgfTransformationSupport::mgfTransformFreeMemory(ParseRuntimeContext * /*context*/) {
    // Each transform context owns its arguments
}
