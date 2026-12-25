#include "vsdk/toolkit/environment/geometry/elements/RayHitFlag.h"

/**
Class implementation of path nodes. These node are building blocks of paths.
and contain necessary information for raytracing-like algorithms
*/


#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/io/wrapper/Vector3DPrinter.h"
#include "vsdk/toolkit/raycasting/common/SimpleRaytracingPathNode.h"

SimpleRaytracingPathNode::SimpleRaytracingPathNode():
        useBsdf(), inBsdf(), outBsdf()
{
    nextNode = nullptr;
    previousNode = nullptr;

}

SimpleRaytracingPathNode::~SimpleRaytracingPathNode() {
}

void
SimpleRaytracingPathNode::print(java::PrintStream *out) const {
    if ( out == nullptr ) {
        return;
    }

    out->printf("Path node at depth %i\n", getDepth());
    out->printf("Pos : ");
    Vector3DPrinter::print(hit.getPoint(), out);
    out->printf("\n");
    out->printf("Norm: ");
    Vector3DPrinter::print(getNormal(), out);
    out->printf("\n");
    if ( previousNode ) {
        out->printf("InF: ");
        Vector3DPrinter::print(getInDirF(), out);
        out->printf("\n");
        out->printf("Cos in  %f\n", getNormal().dotProduct(getInDirF()));
        out->printf("GCos in %f\n", hit.getPatch()->getNormal().dotProduct(getInDirF()));
    }
    if ( nextNode ) {
        out->printf("OutF: ");
        Vector3DPrinter::print(nextNode->getInDirT(), out);
        out->printf("\n");
        out->printf("Cos out %f\n", getNormal().dotProduct(nextNode->getInDirT()));
        out->printf("GCos out %f\n", hit.getPatch()->getNormal().dotProduct(nextNode->getInDirT()));
    }
}

/**
GetPreviousBsdf

Searches back in the path to find the bsdf on the outside
of the current path/material. The last node should be
a back hit -> Leaving ray-type. If not, the current bsdf
is returned and an error is reported
*/

/**
Helper routine, searches the corresponding 'Enters' node for this node
*/

SimpleRaytracingPathNode *
SimpleRaytracingPathNode::GetMatchingNode() const {
    const PhongMaterial *const thisBsdf = useBsdf;
    int backHits;
    SimpleRaytracingPathNode *tmpNode = previous();
    SimpleRaytracingPathNode *matchedNode = nullptr;
    backHits = 1;

    while ( tmpNode && backHits > 0 ) {
        switch ( tmpNode->getRayType() ) {
            case PathRayType::ENTERS:
                if ( tmpNode->hit.getPatch()->getMaterial() == thisBsdf ) {
                    backHits--; // Entering point in this material
                }
                break;
            case PathRayType::LEAVES:
                if ( tmpNode->inBsdf == thisBsdf ) {
                    backHits++; // Leaves the same material more than one time
                }
                break;
            case PathRayType::REFLECTS:
                break;
            default:
                Logger::reportMessage("SimpleRaytracingPathNode", Logger::ERROR, "CPathNode::GetMatchingNode", "Wrong ray type in path");
        }

        matchedNode = tmpNode;
        tmpNode = tmpNode->previous();
    }

    if ( backHits == 0 ) {
        return matchedNode;
    } else {
        return nullptr;  // No matching node
    }
}

const PhongMaterial *
SimpleRaytracingPathNode::getPreviousBsdf() const {
    if ( !(hit.getFlags() & RayHitFlag::BACK) ) {
        Logger::reportMessage("SimpleRaytracingPathNode", Logger::ERROR, "CPathNode::getPreviousBsdf", "Last node not a back hit");
        return inBsdf;  // Should not happen
    }

    if ( hit.getPatch()->getMaterial() != inBsdf ) {
        Logger::reportMessage("SimpleRaytracingPathNode", Logger::WARNING, "CPathNode::GetPreviousBtdf", "Last back hit has wrong bsdf");
    }

    // Find the corresponding ray that enters the material
    SimpleRaytracingPathNode *const matchedNode = GetMatchingNode();

    if ( matchedNode == nullptr ) {
        Logger::reportMessage("SimpleRaytracingPathNode", Logger::WARNING, "CPathNode::GetPreviousBtdf", "No corresponding entering ray");
        return inBsdf;  // Should not happen
    }

    return matchedNode->inBsdf;
}

void
SimpleRaytracingPathNode::assignBsdfAndNormal() {
    const PhongMaterial *thisMaterial;

    if ( hit.getPatch() == nullptr ) {
        // Invalid node
        return;
    }

    thisMaterial = hit.getPatch()->getMaterial();

    setNormal(hit.getNormal()); // Possible double format

    // Assign bsdf's
    useBsdf = thisMaterial;

    if ( hit.getFlags() & RayHitFlag::FRONT ) {
        outBsdf = useBsdf; // In filled in when creating this node
    } else {
        // BACK HIT
        outBsdf = getPreviousBsdf();
    }
}

#endif
