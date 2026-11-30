package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;

/**
Sequence of the Spar objects that handle a path, visited in order. It does
not own them.
*/
public final class SparList {
    private final ArrayList<Spar> spars;

    public SparList() {
        spars = new ArrayList<>();
    }

    /**
    Inserts spar before the current first one (as Java's List.addFirst)
    */
    public void addFirst(Spar spar) {
        spars.add(0, spar);
    }

    public void clear() {
        spars.clear();
    }

    public SparContribution
    handlePath(
        SparConfig config,
        BiPath path)
    {
        ColorRgb radiance = new ColorRgb(0.0, 0.0, 0.0);
        ColorRgb bptRadiance = new ColorRgb(0.0, 0.0, 0.0);

        for ( int i = 0; i < spars.size(); i++ ) {
            final Spar spar = spars.get(i);
            final ColorRgb contribution = spar.handlePath(config, path);

            if ( spar == config.leSpar ) {
                bptRadiance = bptRadiance.add(contribution);
            } else {
                radiance = radiance.add(contribution);
            }
        }
        return new SparContribution(radiance, bptRadiance);
    }
}
