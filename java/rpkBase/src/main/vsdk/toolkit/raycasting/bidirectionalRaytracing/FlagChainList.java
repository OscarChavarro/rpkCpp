package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;

/**
List of flag chains, in insertion order. All chains in a list have the same
length. The list owns copies of the chains added to it.
*/
public final class FlagChainList {
    private final ArrayList<FlagChain> chains;
    private int length;
    private int count;

    public FlagChainList() {
        chains = new ArrayList<>();
        length = 0;
        count = 0;
    }

    public int getLength() {
        return length;
    }

    public int getCount() {
        return count;
    }

    public void clear() {
        chains.clear();
        count = 0;
        length = 0;
    }

    public void add(FlagChainList list) {
        // Add all chains in 'list' (the size is read once, so a list may be
        // added to itself)
        final int listSize = list.chains.size();

        for ( int i = 0; i < listSize; i++ ) {
            add(list.chains.get(i));
        }
    }

    public void add(FlagChain chain) {
        if ( count > 0 ) {
            if ( chain.length != length ) {
                Logger.reportMessage(this, Logger.ERROR, "CChainList::add", "Wrong length flag chain inserted!");
                return;
            }
        } else {
            // first element
            length = chain.length;
        }

        count++;
        chains.add(new FlagChain(chain));
    }

    public void addDisjoint(FlagChain chain) {
        if ( count > 0 ) {
            if ( chain.length != length ) {
                Logger.reportMessage(this, Logger.ERROR, "CChainList::add", "Wrong length flag chain inserted!");
                return;
            }
        } else {
            // first element
            length = chain.length;
        }

        boolean found = false;

        for ( int i = 0; i < chains.size() && !found; i++ ) {
            found = FlagChain.compare(chains.get(i), chain);
        }

        if ( !found ) {
            count++;
            chains.add(new FlagChain(chain));
        }
    }

    public ColorRgb compute(BiPath path) {
        ColorRgb result = new ColorRgb(0.0, 0.0, 0.0);

        for ( int i = 0; i < chains.size(); i++ ) {
            final ColorRgb tmpCol = chains.get(i).compute(path);
            result = (new ColorRgb(tmpCol)).add(result);
        }

        return new ColorRgb(result);
    }

    /**
    simplify the chain list returning the equivalent
    simplified chain list. Equal entries MAY be reduced to a
    single entry! (So in fact no equal entries is advisable)
    */
    public FlagChainList simplify() {
        // Try a simple simplification scheme, just comparing pair wise chains
        FlagChainList newList = new FlagChainList();
        final int listSize = chains.size();

        if ( listSize > 0 ) {
            FlagChain c1 = chains.get(0);

            for ( int i = 1; i < listSize; i++ ) {
                final FlagChain c2 = chains.get(i);
                final FlagChain cCombined = FlagChain.combine(c1, c2);
                if ( cCombined != null ) {
                    c1 = cCombined; // Combined
                } else {
                    newList.add(c1);
                    c1 = c2;
                }
            }

            // Add final chain still in c1
            newList.add(c1);
        }

        return newList;
    }
}
