/**
Class definition of path nodes. These node are building blocks of paths.
and contain necessary information for raytracing-like algorithms: the vertex
of VITRAL (directions, densities, scattering value) with the RenderPark hit,
the media around it and the links of the path
*/

package vsdk.toolkit.raycasting.common;

import vsdk.toolkit.environment.material.PhongMaterial;
import java.io.PrintStream;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.io.wrapper.Vector3DPrinter;
import vsdk.toolkit.environment.geometry.elements.RayHitFlag;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.render.sampling.PathRayType;
import vsdk.toolkit.render.sampling.PathVertex;

// Type definitions used in CPathNode

// -- TODO clean up, additional functions that are now duplicated
// -- in the samplers, accessor methods, splitting in a
// -- path node and spear rate connections

public class SimpleRaytracingPathNode extends PathVertex {
    public RpkRayHit hit;
    public BsdfComp bsdfComp;

    public PhongMaterial useBsdf; // bsdf used for scattering
    public PhongMaterial inBsdf; // Medium of incoming ray
    public PhongMaterial outBsdf; //Medium of a possible transmitted ray (other side of normal)

    private SimpleRaytracingPathNode nextNode;
    private SimpleRaytracingPathNode previousNode;

    public SimpleRaytracingPathNode() {
        hit = new RpkRayHit();
        bsdfComp = new BsdfComp();

        useBsdf = null;
        inBsdf = null;
        outBsdf = null;

        nextNode = null;
        previousNode = null;
    }

    // Navigation in a path
    public SimpleRaytracingPathNode next() {
        return nextNode;
    }

    public SimpleRaytracingPathNode previous() {
        return previousNode;
    }

    public void setNext(SimpleRaytracingPathNode node) {
        nextNode = node;
    }

    public void setPrevious(SimpleRaytracingPathNode node) {
        previousNode = node;
    }

    public void attach(SimpleRaytracingPathNode node) {
        nextNode = node;
        node.setPrevious(this);
    }

    public void ensureNext() {
        if (nextNode == null) {
            attach(new SimpleRaytracingPathNode());
        }
    }

    public void print(PrintStream out) {
        if (out == null) {
            return;
        }

        out.printf("Path node at depth %d\n", getDepth());
        out.printf("Pos : ");
        Vector3DPrinter.print(hit.getPoint(), out);
        out.printf("\n");
        out.printf("Norm: ");
        Vector3DPrinter.print(getNormal(), out);
        out.printf("\n");
        if (previousNode != null) {
            out.printf("InF: ");
            Vector3DPrinter.print(getInDirF(), out);
            out.printf("\n");
            out.printf("Cos in  %f\n", getNormal().dotProduct(getInDirF()));
            out.printf("GCos in %f\n", hit.getPatch().getNormal().dotProduct(getInDirF()));
        }
        if (nextNode != null) {
            out.printf("OutF: ");
            Vector3DPrinter.print(nextNode.getInDirT(), out);
            out.printf("\n");
            out.printf("Cos out %f\n", getNormal().dotProduct(nextNode.getInDirT()));
            out.printf("GCos out %f\n", hit.getPatch().getNormal().dotProduct(nextNode.getInDirT()));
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
    protected SimpleRaytracingPathNode GetMatchingNode() {
        final PhongMaterial thisBsdf = useBsdf;
        int backHits = 1;
        SimpleRaytracingPathNode tmpNode = previous();
        SimpleRaytracingPathNode matchedNode = null;

        while (tmpNode != null && backHits > 0) {
            switch (tmpNode.getRayType()) {
                case ENTERS:
                    if (tmpNode.hit.getPatch().getMaterial() == thisBsdf) {
                        backHits--; // Entering point in this material
                    }
                    break;
                case LEAVES:
                    if (tmpNode.inBsdf == thisBsdf) {
                        backHits++; // Leaves the same material more than one time
                    }
                    break;
                case REFLECTS:
                    break;
                default:
                    Logger.reportMessage(this, Logger.ERROR, "CPathNode::GetMatchingNode", "Wrong ray type in path");
            }

            matchedNode = tmpNode;
            tmpNode = tmpNode.previous();
        }

        if (backHits == 0) {
            return matchedNode;
        }
        else {
            return null;  // No matching node
        }
    }

    public PhongMaterial getPreviousBsdf() {
        if ((hit.getFlags() & RayHitFlag.BACK) == 0) {
            Logger.reportMessage(this, Logger.ERROR, "CPathNode::getPreviousBsdf", "Last node not a back hit");
            return inBsdf;  // Should not happen
        }

        if (hit.getPatch().getMaterial() != inBsdf) {
            Logger.reportMessage(this, Logger.WARNING, "CPathNode::GetPreviousBtdf", "Last back hit has wrong bsdf");
        }

        // Find the corresponding ray that enters the material
        final SimpleRaytracingPathNode matchedNode = GetMatchingNode();

        if (matchedNode == null) {
            Logger.reportMessage(this, Logger.WARNING, "CPathNode::GetPreviousBtdf", "No corresponding entering ray");
            return inBsdf;  // Should not happen
        }

        return matchedNode.inBsdf;
    }

    public void assignBsdfAndNormal() {
        final PhongMaterial thisMaterial;

        if (hit.getPatch() == null) {
            // Invalid node
            return;
        }

        thisMaterial = hit.getPatch().getMaterial();

        setNormal(hit.getNormal()); // Possible double format

        // Assign bsdf's
        useBsdf = thisMaterial;

        if ((hit.getFlags() & RayHitFlag.FRONT) != 0) {
            outBsdf = useBsdf; // In filled in when creating this node
        }
        else {
            // BACK HIT
            outBsdf = getPreviousBsdf();
        }
    }

    public boolean ends() {
        return (getRayType() == PathRayType.STOPS) || (getRayType() == PathRayType.ENVIRONMENT);
    }
}
