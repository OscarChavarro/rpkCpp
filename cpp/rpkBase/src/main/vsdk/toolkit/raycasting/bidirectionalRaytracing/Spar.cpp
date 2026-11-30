#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/statistics/Statistics.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

Spar::Spar() {
    m_contrib = new ContribHandler[SparPathGroupInfo::MAX_PATH_GROUPS];
    m_sparList = new SparList[SparPathGroupInfo::MAX_PATH_GROUPS];
}

Spar::~Spar() {
    delete[] m_contrib;
    delete[] m_sparList;
}

void
Spar::init(SparConfig *config, RadianceMethod */*radianceMethod*/) {
    for ( int i = 0; i < SparPathGroupInfo::MAX_PATH_GROUPS; i++ ) {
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
    return ColorRgb(0.0, 0.0, 0.0);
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

    if ( radianceMethod == nullptr ) {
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

SparContribution
SparList::handlePath(
    SparConfig *config,
    BiPath *path)
{
    ColorRgb radiance(0.0, 0.0, 0.0);
    ColorRgb bptRadiance(0.0, 0.0, 0.0);

    for ( long i = 0; i < spars.size(); i++ ) {
        Spar *spar = spars[i];
        const ColorRgb contribution = spar->handlePath(config, path);

        if ( spar == config->leSpar ) {
            bptRadiance = bptRadiance.add(contribution);
        } else {
            radiance = radiance.add(contribution);
        }
    }
    return {radiance, bptRadiance};
}
