#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

Spar::Spar() {
    m_contrib = new ContribHandler[SPAR_MAX_PATH_GROUPS];
    m_sparList = new SparList[SPAR_MAX_PATH_GROUPS];
}

Spar::~Spar() {
    delete[] m_contrib;
    delete[] m_sparList;
}

void
Spar::init(SparConfig *config, RadianceMethod */*radianceMethod*/) {
    for ( int i = 0; i < SPAR_MAX_PATH_GROUPS; i++ ) {
        m_contrib[i].init(config->baseConfig->maximumPathDepth);
        m_sparList[i].clear();
    }
}

/**
MainInit spar with a comma separated list of regular expressions
*/
void
Spar::parseAndInit(int group, char *regExp) {
    int beginPos = 0;
    int endPos = 0;
    char tmpChar;

    while ( regExp[endPos] != '\0' ) {
        if ( regExp[endPos] == ',' ) {
            // Next RegExp
            tmpChar = regExp[endPos];
            regExp[endPos] = '\0';

            m_contrib[group].addRegExp(regExp + beginPos);

            regExp[endPos] = tmpChar; // Restore
            beginPos = endPos + 1; // Begin next regexp
        }

        endPos++;
    }

    // Still parse last regexp in list
    if ( beginPos != endPos ) {
        m_contrib[group].addRegExp(regExp + beginPos);
    }
}

/**
Handles a bidirectional path. Image contribution
is returned. Normally this is a contribution for the pixel
affected by the path
*/
ColorRgb
Spar::handlePath(SparConfig */*config*/, BiPath */*path*/) {
    ColorRgb result;

    result = ColorRgb(0.0, 0.0, 0.0);

    return result;
}

void
LeSpar::init(SparConfig *sparConfig, RadianceMethod *radianceMethod) {
    Spar::init(sparConfig, radianceMethod);

    // Disjoint path group for BPT
    if ( sparConfig->baseConfig->doLe ) {
        parseAndInit(DISJOINT_GROUP, sparConfig->baseConfig->leRegExp);
    }

    if ( sparConfig->baseConfig->doWeighted ) {
        parseAndInit(LD_GROUP, sparConfig->baseConfig->wleRegExp);
        m_sparList[LD_GROUP].addFirst(sparConfig->ldSpar);
    }
}

void
LDSpar::init(SparConfig *sparConfig, RadianceMethod *radianceMethod) {
    Spar::init(sparConfig, radianceMethod);

    if ( !(sparConfig->baseConfig->doLD || sparConfig->baseConfig->doWeighted) ) {
        return;
    }

    if ( radianceMethod == NULL ) {
        Logger::reportMessage("Spar", Logger::ERROR, "CLDSpar::mainInitApplication", "Galerkin Radiance method not active !");
    }

    // Overlap group
    if ( sparConfig->baseConfig->doLD ) {
        parseAndInit(DISJOINT_GROUP, sparConfig->baseConfig->ldRegExp);
    }

    if ( sparConfig->baseConfig->doWeighted ) {
        parseAndInit(LD_GROUP, sparConfig->baseConfig->wldRegExp);
        m_sparList[LD_GROUP].addFirst(sparConfig->leSpar);
    }
}

SparList::SparList():
    spars()
{
}

SparList::~SparList() {
}

void
SparList::addFirst(Spar *spar) {
    spars.add(0, spar);
}

void
SparList::clear() {
    spars.clear();
}

void
SparList::handlePath(
    SparConfig *config,
    BiPath *path,
    ColorRgb *fRad,
    ColorRgb *fBpt)
{
    ColorRgb col;
    double fBptR = 0.0;
    double fBptG = 0.0;
    double fBptB = 0.0;
    double fRadR = 0.0;
    double fRadG = 0.0;
    double fRadB = 0.0;

    *fBpt = ColorRgb(0.0, 0.0, 0.0);
    *fRad = ColorRgb(0.0, 0.0, 0.0);

    for ( long i = 0; i < spars.size(); i++ ) {
        Spar *spar = spars.get(i);
        col = spar->handlePath(config, path);

        if ( spar == config->leSpar ) {
            fBptR += col.getR();
            fBptG += col.getG();
            fBptB += col.getB();
        } else {
            fRadR += col.getR();
            fRadG += col.getG();
            fRadB += col.getB();
        }
    }

    *fBpt = ColorRgb(fBptR, fBptG, fBptB);
    *fRad = ColorRgb(fRadR, fRadG, fRadB);
}
