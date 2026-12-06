package vsdk.toolkit.raycasting.stochasticRaytracing;

/**
A full path, basically an array of 'numberOfNodes' path nodes
*/
public class StochasticRaytracingPath {
    public int numberOfNodes;
    public int nodesAllocated;
    public StochasticRaytracingPathNode[] nodes;

    public StochasticRaytracingPath() {
        numberOfNodes = 0;
        nodesAllocated = 0;
        nodes = null;
    }
}
