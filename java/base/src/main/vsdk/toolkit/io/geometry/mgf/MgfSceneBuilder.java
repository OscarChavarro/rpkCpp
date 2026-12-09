package vsdk.toolkit.io.geometry.mgf;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;

/**
Receiver of the scene that the MGF reader parses. The reader keeps the MGF
syntax, its contexts and transforms, and decides every vertex, face, surface
and object; a builder turns those decisions into a scene model. The calls come
in the order of the MGF input, and a builder that numbers what it creates
must keep that order.
Vertices are named by the handle that addVertex returns: its position in
creation order, from 0, as for materials, so that the calls recorded for
one builder can be given to another. A vertex may be used by faces of later
surfaces. A face is given by the handles of its vertices,
already split by the reader into triangles and convex quadrilaterals.
*/
public interface MgfSceneBuilder {
    // Results of endObject
    int OBJECT_CLOSED_WITH_GEOMETRY = 0;
    int OBJECT_CLOSED_EMPTY = 1;
    int OBJECT_STACK_UNDERFLOW = 2;

    // Materials: the handle of a definition is its position in definition
    // order, from 0; handle -1 is the builder's initial material, used until
    // the first selection. The builder copies what it keeps of the definition,
    // and reports what it finds wrong in it to warnings (the reader's, at the
    // position of the face that uses the material)
    int defineMaterial(MgfMaterialDefinition definition, MgfWarningReporter warnings);

    void selectMaterial(int materialHandle);

    // A surface is a run of faces with one material
    void beginSurface();

    // Returns true when the surface had faces and was kept; objectName is
    // empty when there is none
    boolean endSurface(String objectName);

    // Objects ('o' scopes) group the surfaces and objects they contain.
    // beginObject returns false when objects are nested too deep
    boolean beginObject();

    int endObject();

    // Start of the input: an empty top level
    void beginScene();

    // End of the input: what is open at the top level becomes the scene
    void endScene();

    // A vertex at a transformed point, with an optional transformed normal
    // (null when there is none)
    int addVertex(Vector3Dd point, Vector3Dd normal);

    // The back face twin of a vertex, for two-sided materials: created once
    // per vertex, at the first call
    void addBackVertex(int vertexHandle);

    // A triangle or a quadrilateral; reversed when the current transform
    // mirrors. withBackFace adds the twin face over the back vertices
    void addFace(int numberOfVertices, int[] vertexHandles, boolean reversed, boolean withBackFace);
}
