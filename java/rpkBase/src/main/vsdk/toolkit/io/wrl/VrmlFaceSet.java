package vsdk.toolkit.io.wrl;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
The model saved by VrmlWriter: a list of polygonal faces, each with its own
vertices (not shared with other faces) and a display color per vertex. It knows
nothing about the radiance method that produced it
*/
public class VrmlFaceSet {
    private final ArrayList<Vector3Dd> points; // Vertex positions, face after face
    private final ArrayList<ColorRgb> colors; // One display color per vertex position
    private final ArrayList<Integer> faceSizes; // Number of vertices of each face

    public VrmlFaceSet() {
        points = new ArrayList<>();
        colors = new ArrayList<>();
        faceSizes = new ArrayList<>();
    }

    public void addFace(int numberOfVertices, Vector3Dd[] facePoints, ColorRgb[] faceColors) {
        for ( int i = 0; i < numberOfVertices; i++ ) {
            points.add(facePoints[i]);
            colors.add(faceColors[i]);
        }
        faceSizes.add(numberOfVertices);
    }

    public int getNumberOfFaces() {
        return faceSizes.size();
    }

    public int getFaceSize(int face) {
        return faceSizes.get(face);
    }

    public int getNumberOfVertices() {
        return points.size();
    }

    public Vector3Dd getPoint(int vertex) {
        return points.get(vertex);
    }

    public ColorRgb getColor(int vertex) {
        return colors.get(vertex);
    }
}
