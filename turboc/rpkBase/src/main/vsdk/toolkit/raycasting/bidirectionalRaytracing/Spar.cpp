#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/Spar.h"

const double Spar::ZERO_EPSILON = 1e-12;

Spar::Spar() {
    contrib = new ContribHandler[SPAR_MAX_PATH_GROUPS];
    sparList = new SparList[SPAR_MAX_PATH_GROUPS];
}

Spar::~Spar() {
    delete[] contrib;
    delete[] sparList;
}

void
Spar::init(SparConfig *config, RadianceMethod */*radianceMethod*/) {
    for ( int i = 0; i < SPAR_MAX_PATH_GROUPS; i++ ) {
        contrib[i].init(config->baseConfig->maximumPathDepth);
        sparList[i].clear();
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

            contrib[group].addRegExp(regExp + beginPos);

            regExp[endPos] = tmpChar; // Restore
            beginPos = endPos + 1; // Begin next regexp
        }

        endPos++;
    }

    // Still parse last regexp in list
    if ( beginPos != endPos ) {
        contrib[group].addRegExp(regExp + beginPos);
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

ColorRgb
Spar::evalFunction(const SparConfig *config, ContribHandler *contribHandler, BiPath *path) const {
    // First readout is filled in the path
    SimpleRaytracingPathNode *readoutNode = path->lightSize == 0 ? path->eyeEndNode : path->lightPath;
    const BsdfComp oldComp = readoutNode->bsdfComp;

    getStoredRadiance(config, readoutNode);

    const ColorRgb color = contribHandler->compute(path);

    // Restore
    readoutNode->bsdfComp = oldComp;

    return color;
}

/**
Standard bi-path pdf evaluation, with weight 1
*/
double
Spar::evalPdfAndWeight(const SparConfig * /*config*/, const BiPath *path) const {
    double pdf = path->evalPdfAcc();

    if ( path->lightSize == 1 ) {
        // Account for the importance sampling of the light point
        pdf = pdf * path->pdfLNE / path->lightEndNode->getPdfFromPrev();
    }

    return 1.0 / pdf;
}

void
Spar::getStoredRadiance(const SparConfig * /*config*/, SimpleRaytracingPathNode *node) const {
    node->bsdfComp.Clear();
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
        sparList[LD_GROUP].addFirst(sparConfig->ldSpar);
    }
}

ColorRgb
LeSpar::handlePath(SparConfig *config, BiPath *path) {
    if ( !config->baseConfig->doLe ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    const ColorRgb color = evalFunction(config, &contrib[DISJOINT_GROUP], path);

    if ( color.average() <= ZERO_EPSILON ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return color.multiply(evalPdfAndWeight(config, path) * path->computeTotalGeomFactor());
}

/**
Standard bidirectional path tracing pdf and weights
*/
double
LeSpar::evalPdfAndWeight(const SparConfig *config, const BiPath *path) const {
    return path->evalPdfAndWeight(config->baseConfig);
}

/**
If the node is on a light source or on the background, the correct value was
already filled in, otherwise any current value is made zero
*/
void
LeSpar::getStoredRadiance(const SparConfig * /*config*/, SimpleRaytracingPathNode *node) const {
    if ( node->getRayType() == ENVIRONMENT ) {
        return;
    }

    const PhongMaterial *material = node->hit.getMaterial();

    if ( material == NULL || !material->hasEmission() ) {
        node->bsdfComp.Clear();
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
        sparList[LD_GROUP].addFirst(sparConfig->leSpar);
    }
}

ColorRgb
LDSpar::handlePath(SparConfig *config, BiPath *path) {
    // Only path tracing paths
    if ( path->lightSize != 0 || !config->baseConfig->doLD ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    const ColorRgb color = evalFunction(config, &contrib[DISJOINT_GROUP], path);

    if ( color.average() <= ZERO_EPSILON ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }
    return color.multiply(evalPdfAndWeight(config, path) * path->computeTotalGeomFactor());
}

void
LDSpar::getStoredRadiance(const SparConfig *config, SimpleRaytracingPathNode *node) const {
    node->bsdfComp.Clear();

    const Patch *patch = node->hit.getPatch();

    if ( config->radianceMethod == NULL || patch == NULL ) {
        return;
    }

    // (u, v) coordinates of intersection point
    double u;
    double v;
    const Vector3Dd position = node->hit.getPoint();
    patch->uv(&position, &u, &v);

    const ColorRgb radiance = config->radianceMethod->getRadiance(
        config->camera, patch, u, v, node->getInDirF(), config->smoothShading, config->epsilon);

    node->bsdfComp.Fill(
        radiance.maximum(ColorRgb(0.0, 0.0, 0.0)),
        ScatteringComponent::REFLECTION_DIFFUSE);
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
