package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.environment.geometry.elements.Patch;

/**
Forward cursor over the lights of a LightList, in insertion order. First()
restarts it; Next() returns null after the last light.
*/
public class LightListIterator {
    private LightList lightList;
    private long nextIndex;

    public LightListIterator(LightList list) {
        lightList = list;
        nextIndex = 0;
    }

    public Patch First(LightList list) {
        lightList = list;
        nextIndex = 0;
        return Next();
    }

    public Patch Next() {
        if ( nextIndex >= lightList.size() ) {
            return null;
        }
        return lightList.lightAt(nextIndex++);
    }
}
