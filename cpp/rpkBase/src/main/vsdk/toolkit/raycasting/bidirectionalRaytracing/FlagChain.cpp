#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/material/BsdfComponentInfo.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/FlagChain.h"

FlagChain::FlagChain(const int paramLength, const bool paramSubtract): length(), subtract() {
    chain = nullptr;

    init(paramLength, paramSubtract);
}

FlagChain::FlagChain(const FlagChain &c): chain(), length(), subtract() {
    init(c.length, c.subtract);

    if ( c.chain != nullptr && chain != nullptr ) {
        for ( int i = 0; i < length; i++ ) {
            chain[i] = c.chain[i];
        }
    }
}

FlagChain::~FlagChain() {
    delete[] chain;
}

void
FlagChain::init(const int inLength, bool const inSubtract) {
    if ( chain != nullptr ) {
        delete[] chain;
    }

    length = inLength;
    subtract = inSubtract;
    if ( inLength > 0 ) {
        chain = new int[inLength];
        for ( int i = 0; i < inLength; i++ ) {
            chain[i] = 0;
        }
    } else {
        chain = nullptr;
    }
}

bool
FlagChain::compare(const FlagChain *c1,
                      const FlagChain *c2) {
    // Determine if equal

    int nrDifferent = 0;

    if ( (c1->length != c2->length) || (c1->subtract != c2->subtract) ) {
        return false;
    }

    for ( int i = 0; (i < c1->length) && (nrDifferent == 0); i++ ) {
        if ( c1->chain[i] != c2->chain[i] ) {
            nrDifferent++;
        }
    }

    // combine into new chain

    if ( nrDifferent == 0 ) {
        // flag chains identical
        return true;
    }

    // Not combinable

    return false;
}

FlagChain *
FlagChain::combine(const FlagChain *c1, const FlagChain *c2) {
    // Determine if combinable
    int nrDifferent = 0;
    int diffIndex = 0;

    if ( (c1->length != c2->length) || (c1->subtract != c2->subtract) ) {
        return nullptr;
    }

    for ( int i = 0; (i < c1->length) && (nrDifferent <= 1); i++ ) {
        if ( c1->chain[i] != c2->chain[i] ) {
            nrDifferent++;
            diffIndex = i;
        }
    }

    // Combine into new chain
    if ( nrDifferent == 0 ) {
        // Flag chains identical - maybe dangerous if someone wants to
        // count one contribution twice...
        return new FlagChain(*c1);
    }

    if ( nrDifferent == 1 ) {
        // Combinable
        FlagChain *newFlagChain = new FlagChain(*c1);
        newFlagChain->chain[diffIndex] = c1->chain[diffIndex] | c2->chain[diffIndex];
        return newFlagChain;
    }

    // Not combinable
    return nullptr;
}

/**
Compute : calculate the product of bsdf components defined
by the chain. Eye and light node ARE INCLUDED
*/
ColorRgb
FlagChain::compute(BiPath *path) const {
    double red = 1.0;
    double green = 1.0;
    double blue = 1.0;
    int eyeSize = path->m_eyeSize;
    int lightSize = path->m_lightSize;

    SimpleRaytracingPathNode *node;

    if ( lightSize + eyeSize != length ) {
        Logger::reportMessage("FlagChain", Logger::ERROR, "FlagChain::Compute", "Wrong path length");
        return ColorRgb(red, green, blue);
    }

    // Flag chain start at the light node and end at the eye node
    node = path->m_lightPath;

    for ( int i = 0; i < lightSize; i++ ) {
        const ColorRgb tmpCol = node->m_bsdfComp.Sum(chain[i]);
        red *= tmpCol.getR();
        green *= tmpCol.getG();
        blue *= tmpCol.getB();
        node = node->next();
    }

    node = path->m_eyePath;

    for ( int i = 0; i < eyeSize; i++ ) {
        const ColorRgb tmpCol = node->m_bsdfComp.Sum(chain[length - 1 - i]);
        red *= tmpCol.getR();
        green *= tmpCol.getG();
        blue *= tmpCol.getB();
        node = node->next();
    }

    if ( subtract ) {
        red = -red;
        green = -green;
        blue = -blue;
    }

    return ColorRgb(red, green, blue);
}

FlagChainList::FlagChainList():
    chains(),
    length(0),
    count(0)
{
}

FlagChainList::~FlagChainList() {
    clear();
}

int
FlagChainList::getLength() const {
    return length;
}

int
FlagChainList::getCount() const {
    return count;
}

void
FlagChainList::clear() {
    for ( long i = 0; i < chains.size(); i++ ) {
        delete chains.get(i);
    }
    chains.clear();
    count = 0;
    length = 0;
}

void
FlagChainList::add(const FlagChainList *list) {
    // Add all chains in 'list' (the size is read once, so a list may be
    // added to itself)
    const long listSize = list->chains.size();

    for ( long i = 0; i < listSize; i++ ) {
        add(*list->chains.get(i));
    }
}

void
FlagChainList::add(const FlagChain &chain) {
    if ( count > 0 ) {
        if ( chain.length != length ) {
            Logger::reportMessage("FlagChain", Logger::ERROR, "CChainList::add", "Wrong length flag chain inserted!");
            return;
        }
    } else {
        // first element
        length = chain.length;
    }

    count++;
    chains.add(new FlagChain(chain));
}

void
FlagChainList::addDisjoint(const FlagChain &chain) {
    if ( count > 0 ) {
        if ( chain.length != length ) {
            Logger::reportMessage("FlagChain", Logger::ERROR, "CChainList::add", "Wrong length flag chain inserted!");
            return;
        }
    } else {
        // first element
        length = chain.length;
    }

    bool found = false;

    for ( long i = 0; i < chains.size() && !found; i++ ) {
        found = FlagChain::compare(chains.get(i), &chain);
    }

    if ( !found ) {
        count++;
        chains.add(new FlagChain(chain));
    }
}

ColorRgb
FlagChainList::compute(BiPath *path) const {
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;

    for ( long i = 0; i < chains.size(); i++ ) {
        const ColorRgb tmpCol = chains.get(i)->compute(path);
        red = red + tmpCol.getR();
        green = green + tmpCol.getG();
        blue = blue + tmpCol.getB();
    }

    return ColorRgb(red, green, blue);
}

/**
simplify the chain list returning the equivalent
simplified chain list. Equal entries MAY be reduced to a
single entry! (So in fact no equal entries is advisable)
The caller owns the returned list.
*/
FlagChainList *
FlagChainList::simplify() const {
    // Try a simple simplification scheme, just comparing pair wise chains
    FlagChainList *newList = new FlagChainList;
    const long listSize = chains.size();

    if ( listSize > 0 ) {
        const FlagChain *c1 = chains.get(0);
        FlagChain *combinedOwned = nullptr; // c1 when it is a combined chain

        for ( long i = 1; i < listSize; i++ ) {
            const FlagChain *c2 = chains.get(i);
            FlagChain *cCombined = FlagChain::combine(c1, c2);
            if ( cCombined != nullptr ) {
                // Combined
                delete combinedOwned;
                combinedOwned = cCombined;
                c1 = cCombined;
            } else {
                newList->add(*c1);
                delete combinedOwned;
                combinedOwned = nullptr;
                c1 = c2;
            }
        }

        // Add final chain still in c1
        newList->add(*c1);
        delete combinedOwned;
    }

    return newList;
}

ContribHandler::ContribHandler() {
    array = nullptr;
    maxLength = 0;
}

void
ContribHandler::init(int paramMaxLength) {
    this->maxLength = paramMaxLength;

    if ( array ) {
        delete[] array;
    }

    // For each length we need a chain list
    array = new FlagChainList[paramMaxLength + 1]; // 0 <= length <= maxlength !!
}

ContribHandler::~ContribHandler() {
    delete[] array;
}

ColorRgb
ContribHandler::compute(BiPath *path) {
    int length;

    length = path->m_eyeSize + path->m_lightSize;

    if ( length > maxLength ) {
        Logger::reportMessage("FlagChain", Logger::ERROR, "CContribHandler::Compute", "Path too long !!");
        return ColorRgb(0.0, 0.0, 0.0);
    }

    return array[length].compute(path);
}

void
ContribHandler::doRegExp(char *regExp, bool subtract) {
    doRegExpGeneral(regExp, subtract);
}

/**
add a group of paths
regExp indicates the regular expression covered by the sampling strategy
The class of covered paths covered by the contrib handler is : (regSPaR)(regPath)
regSPar is not needed here. The regExp must ensure disjoint paths!
*/
void
ContribHandler::addRegExp(char *regExp) {
    if ( regExp[0] == '-' ) {
        doRegExp(&regExp[1], true);
    } else {
        doRegExp(regExp, false);
    }
}

void
ContribHandler::doSyntaxError(const char *errString) {
    Logger::reportMessage("FlagChain", Logger::ERROR, "Flag chain Syntax Error", errString);
    init(maxLength);
}

bool
ContribHandler::getFlags(const char *regExp, int *pos, int *flags) {
    char c;
    int p = *pos;

    *flags = 0;

    if ( regExp[p++] != '(' ) {
        doSyntaxError("getFlags: '(' expected");
        return false;
    }

    while ( (c = regExp[p++]) != ')' ) {
        switch ( c ) {
            case 'S':
                switch ( regExp[p] ) {
                    case 'T':
                        p++;
                        *flags |= ScatteringComponent::TRANSMISSION_SPECULAR;
                        break;
                    case 'R':
                        p++;
                        *flags |= ScatteringComponent::REFLECTION_SPECULAR;
                        break;
                    default:
                        *flags |= ScatteringComponent::TRANSMISSION_SPECULAR | ScatteringComponent::REFLECTION_SPECULAR;
                        break;
                }
                break;
            case 'G':
                switch ( regExp[p] ) {
                    case 'T':
                        p++;
                        *flags |= ScatteringComponent::TRANSMISSION_GLOSSY;
                        break;
                    case 'R':
                        p++;
                        *flags |= ScatteringComponent::REFLECTION_GLOSSY;
                        break;
                    default:
                        *flags |= ScatteringComponent::TRANSMISSION_GLOSSY | ScatteringComponent::REFLECTION_GLOSSY;
                        break;
                }
                break;
            case 'D':
                switch ( regExp[p] ) {
                    case 'T':
                        p++;
                        *flags |= ScatteringComponent::TRANSMISSION_DIFFUSE;
                        break;
                    case 'R':
                        p++;
                        *flags |= ScatteringComponent::REFLECTION_DIFFUSE;
                        break;
                    default:
                        *flags |= ScatteringComponent::TRANSMISSION_DIFFUSE | ScatteringComponent::REFLECTION_DIFFUSE;
                        break;
                }
                break;
            case 'X':
                switch ( regExp[p] ) {
                    case 'T':
                        p++;
                        *flags |= (ScatteringComponent::TRANSMISSION_DIFFUSE | ScatteringComponent::TRANSMISSION_GLOSSY |
                                   ScatteringComponent::TRANSMISSION_SPECULAR);
                        break;
                    case 'R':
                        p++;
                        *flags |= (ScatteringComponent::REFLECTION_DIFFUSE | ScatteringComponent::REFLECTION_GLOSSY |
                                   ScatteringComponent::REFLECTION_SPECULAR);
                        break;
                    default:
                        *flags |= BsdfComponentInfo::BSDF_ALL_COMPONENTS;
                        break;
                }
                break;
            case 'L':
                if ( regExp[p] != 'X' ) {
                    doSyntaxError("getFlags: No 'X' after 'L'. Only LX supported");
                    return false;
                }
                p++;
                *flags = BsdfComponentInfo::BSDF_ALL_COMPONENTS;
                break;
            case 'E':
                if ( regExp[p] != 'X' ) {
                    doSyntaxError("getFlags: No 'X' after 'E'. Only EX supported");
                    return false;
                }
                p++;
                *flags = BsdfComponentInfo::BSDF_ALL_COMPONENTS;
                break;
            case '|':
                break;  // Do Nothing because we don't support other operators
            default:
                doSyntaxError("getFlags: Unexpected character in token");
                return false;
        }
    }

    *pos = p;
    return true;
}

bool
ContribHandler::getToken(const char *regExp, int *pos, char *token, int *flags) {
    switch ( regExp[*pos] ) {
        case '\0':
            return false;
        case '+':
            *token = '+';
            (*pos)++;
            break;
        case '*':
            *token = '*';
            (*pos)++;
            break;
        case '(':
            *token = 'F';
            return getFlags(regExp, pos, flags);
        default:
            doSyntaxError("Unknown token");
            return false;
    }

    return true;
}

void
ContribHandler::doRegExpGeneral(const char *regExp, bool subtract) {
    FlagChain c;


    // Build iteration arrays (not tree so no nested brackets!)
    const int MAX_REGEXP_ITEMS = 15;

    int flagArray[MAX_REGEXP_ITEMS];
    char typeArray[MAX_REGEXP_ITEMS];
    int countArray[MAX_REGEXP_ITEMS];
    int pos = 0;
    int tokenCount = -1;
    int iteratorCount = 0;
    char token;
    int data;

    while ( getToken(regExp, &pos, &token, &data) ) {
        if ( token == 'F' ) {
            // A flag was read

            if ( tokenCount == MAX_REGEXP_ITEMS - 1 ) {
                doSyntaxError("Too many tokens in regexp");
                return;
            }

            tokenCount++;
            flagArray[tokenCount] = data;
            typeArray[tokenCount] = ' ';
            countArray[tokenCount] = 0;
        } else {
            // An iteration token was read
            if ( tokenCount == -1 ) {
                doSyntaxError("Initial iteration token");
                return;
            }

            if ( token == '+' ) {
                // Transform '+' in ' *'
                if ( tokenCount == MAX_REGEXP_ITEMS - 1 ) {
                    doSyntaxError("Too many tokens in regexp");
                    return;
                }

                flagArray[tokenCount + 1] = flagArray[tokenCount];
                tokenCount++;
                token = '*';
            }

            typeArray[tokenCount] = token;
            countArray[tokenCount] = 0;

            if ( (token == '*') || (token == '+') ) {
                iteratorCount++;
            }
        }
    }

    if ( tokenCount == -1 ) {
        // No tokens read ?!
        doSyntaxError("No tokens in regexp");
        return;
    }

    tokenCount++;
    typeArray[tokenCount] = 0;


    // Iterate all possible lengths
    int beginLength = tokenCount - iteratorCount;
    int endLength = maxLength;
    int iteratorsFound;
    int remember;
    int maxIteration;
    int iterationsDone;
    int nextIterationsDone;
    int num;
    bool done;

    if ( iteratorCount == 0 ) {
        // No iterators, we need just one chain length

        endLength = beginLength;
    }

    for ( int length = beginLength; length <= endLength; length++ ) {
        FlagChainList tmpList;
        c.init(length, subtract);

        maxIteration = length - tokenCount + iteratorCount;

        done = false;

        iterationsDone = 0;
        nextIterationsDone = 0;

        while ( !done ) {
            iteratorsFound = 0;
            remember = 0;
            pos = 0; // Number of flags filled in

            for ( int i = 0; i < tokenCount; i++ ) {
                if ( typeArray[i] == ' ' ) {
                    if ( c.chain != nullptr ) {
                        c.chain[pos] = flagArray[i];
                    }
                    pos++;
                } else {
                    // typeArray[i] == '*' !  Choose a number

                    iteratorsFound++;
                    if ( iteratorsFound == iteratorCount ) {
                        // Last iterator : fill in
                        num = maxIteration - iterationsDone;
                        if ( iteratorCount == 1 || remember ) {
                            done = true;  // Only one possible combination or all tried
                        }
                    } else {
                        num = countArray[i];
                        if ( iteratorsFound == 1 ) {
                            // First Iterator
                            countArray[i]++;
                            nextIterationsDone++;
                            if ( nextIterationsDone > maxIteration ) {
                                // Too many
                                nextIterationsDone -= countArray[i];
                                countArray[i] = 0;
                                remember = true;
                            } else {
                                remember = false;
                            }
                        } else {
                            // In between iterator
                            if ( remember ) {
                                // Overflow for next iteration
                                countArray[i]++;
                                nextIterationsDone++;
                                if ( nextIterationsDone > maxIteration ) {
                                    // Too many
                                    nextIterationsDone -= countArray[i];
                                    countArray[i] = 0;
                                    remember = true;
                                } else {
                                    remember = false;
                                }
                            }
                        }
                    }

                    // Set num flags
                    for ( int j = 0; j < num; j++ ) {
                        c.chain[pos] = flagArray[i];
                        pos++;
                    }
                }
            }

            iterationsDone = nextIterationsDone;
            tmpList.addDisjoint(c);

            if ( iteratorCount == 0 ) {
                done = true;
            }
        }

        FlagChainList *simplified = tmpList.simplify();
        array[length].add(simplified); // Add all chains
        delete simplified;
    }
}
