/**
Specification of the Stored Partial Radiance class
*/

package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.raycasting.common.BsdfComp;
import vsdk.toolkit.raycasting.common.SimpleRaytracingPathNode;
import vsdk.toolkit.scene.RadianceMethod;

public class Spar {
    // Contributions not above this average are taken as zero
    protected static final double ZERO_EPSILON = 1e-12;

    public ContribHandler[] contrib;
    public SparList[] sparList;

    public Spar() {
        contrib = new ContribHandler[SparPathGroupInfo.MAX_PATH_GROUPS];
        sparList = new SparList[SparPathGroupInfo.MAX_PATH_GROUPS];

        for ( int i = 0; i < SparPathGroupInfo.MAX_PATH_GROUPS; i++ ) {
            contrib[i] = new ContribHandler();
            sparList[i] = new SparList();
        }
    }

    public void init(SparConfig config, RadianceMethod radianceMethod) {
        for ( int i = 0; i < SparPathGroupInfo.MAX_PATH_GROUPS; i++ ) {
            contrib[i].init(config.baseConfig.maximumPathDepth);
            sparList[i].clear();
        }
    }

    /**
    MainInit spar with a comma separated list of regular expressions
    */
    public void parseAndInit(int group, String regExp) {
        if ( regExp == null ) {
            return;
        }

        int beginPos = 0;
        int endPos = 0;

        while ( endPos < regExp.length() ) {
            if ( regExp.charAt(endPos) == ',' ) {
                // Next RegExp
                contrib[group].addRegExp(regExp.substring(beginPos, endPos));
                beginPos = endPos + 1; // Begin next regexp
            }

            endPos++;
        }

        // Still parse last regexp in list
        if ( beginPos != endPos ) {
            contrib[group].addRegExp(regExp.substring(beginPos, endPos));
        }
    }

    /**
    Handles a bidirectional path. Image contribution
    is returned. Normally this is a contribution for the pixel
    affected by the path
    */
    public ColorRgb handlePath(SparConfig config, BiPath path) {
        return new ColorRgb(0.0, 0.0, 0.0);
    }

    /**
    Evaluates the radiance function with a certain contrib handler
    */
    public ColorRgb evalFunction(SparConfig config, ContribHandler contribHandler, BiPath path) {
        // First readout is filled in the path
        SimpleRaytracingPathNode readoutNode = path.lightSize == 0 ? path.eyeEndNode : path.lightPath;
        final BsdfComp oldComp = new BsdfComp(readoutNode.bsdfComp);

        getStoredRadiance(config, readoutNode);

        final ColorRgb color = contribHandler.compute(path);

        // Restore
        readoutNode.bsdfComp = oldComp;

        return color;
    }

    /**
    Standard bi-path pdf evaluation, with weight 1. Returns weight / pdf
    */
    public double evalPdfAndWeight(SparConfig config, BiPath path) {
        double pdf = path.evalPdfAcc();

        if ( path.lightSize == 1 ) {
            // Account for the importance sampling of the light point
            pdf = pdf * path.pdfLNE / path.lightEndNode.getPdfFromPrev();
        }

        return 1.0 / pdf;
    }

    /**
    Replaces the bsdf components of the readout node by the stored radiance
    */
    public void getStoredRadiance(SparConfig config, SimpleRaytracingPathNode node) {
        node.bsdfComp.Clear();
    }
}
