/**
Saves a model as a VRML 2.0 file: the viewpoints of the camera and one
IndexedFaceSet with a color per vertex, taken from a VrmlFaceSet. Building the
face set from the result of a radiance computation is the caller's work
*/

package vsdk.toolkit.io.wrl;

import java.io.OutputStream;
import java.util.Locale;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.environment.camera.Camera;

public class VrmlWriter {
    private static final int MAXIMUM_CAMERA_STACK = 20;
    private static final String RPK_HOME = "http://www.cs.kuleuven.ac.be/cwis/research/graphics/RENDERPARK/";

    private static final Camera[] cameraStack = new Camera[MAXIMUM_CAMERA_STACK];

    static {
        for (int i = 0; i < cameraStack.length; i++) {
            cameraStack[i] = new Camera();
        }
    }

    private static void writeFormatted(OutputStream outputStream, String format, Object... arguments) {
        if (outputStream == null || format == null) {
            return;
        }

        String text;
        try {
            text = String.format(Locale.US, format, arguments);
        }
        catch (Exception ignored) {
            text = "";
        }

        if (text.isEmpty()) {
            return;
        }

        byte[] bytes = text.getBytes(java.nio.charset.StandardCharsets.UTF_8);
        FilePersistenceElement.writeBytes(outputStream, bytes, bytes.length);
    }

    /**
Returns pointer to the next saved camera. If previous==nullptr, the first saved
camera is returned. In subsequent calls, the previous camera returned
by this function should be passed as the parameter. If all saved cameras
have been iterated over, nullptr is returned
*/
    private static Camera nextSavedCamera(Camera previous) {
        if (previous == null) {
            return null;
        }

        int index = -1;
        for (int i = 0; i < cameraStack.length; i++) {
            if (cameraStack[i] == previous) {
                index = i;
                break;
            }
        }

        if (index <= 0) {
            return null;
        }
        return cameraStack[index - 1];
    }

    /**
Compute a rotation that will rotate the current "up"-direction to the Y axis.
Y-axis positions up in VRML2.0
*/
    private static Matrix4x4d transformModel(Camera camera, Vector3Dd[] modelRotationAxis, double[] modelRotationAngle, double epsilon) {
        Vector3Dd upAxis = new Vector3Dd(0.0, 1.0, 0.0);
        double cosA = camera.getUp().dotProduct(upAxis);
        if (cosA < 1.0 - epsilon) {
            modelRotationAngle[0] = (double)Math.acos(cosA);
            modelRotationAxis[0] = camera.getUp().crossProduct(upAxis);
            modelRotationAxis[0] = modelRotationAxis[0].normalized(epsilon);
            return new Matrix4x4d().axisRotation(modelRotationAngle[0], modelRotationAxis[0]);
        }

        modelRotationAxis[0] = new Vector3Dd(0.0, 1.0, 0.0);
        modelRotationAngle[0] = 0.0;
        Matrix4x4d identity = new Matrix4x4d();
        return identity;
    }

    /**
    Recovers the rotation axis and angle from the given rotation matrix.
    There is no check whether the transform really is a rotation.
    angle and axis are one-element output holders.
    */
    private static void recoverRotationParameters(Matrix4x4d rotation, double[] angle, Vector3Dd[] axis, double epsilon) {
        final double c = (rotation.get(0, 0) + rotation.get(1, 1) + rotation.get(2, 2) - 1.0) * 0.5;
        if ( c > 1.0 - epsilon ) {
            angle[0] = 0.0;
            axis[0] = new Vector3Dd(0.0, 0.0, 1.0);
        }
        else if ( c < -1.0 + epsilon ) {
            angle[0] = (double)Math.PI;
            double x = (double)Math.sqrt((rotation.get(0, 0) + 1.0) * 0.5);
            double y = (double)Math.sqrt((rotation.get(1, 1) + 1.0) * 0.5);
            double z = (double)Math.sqrt((rotation.get(2, 2) + 1.0) * 0.5);

            // Assume x positive, determine sign of y and z
            if ( rotation.get(1, 0) < 0.0 ) {
                y = -y;
            }
            if ( rotation.get(2, 0) < 0.0 ) {
                z = -z;
            }
            axis[0] = new Vector3Dd(x, y, z);
        }
        else {
            angle[0] = (double)Math.acos(c);
            final double s = (double)Math.sqrt(1.0 - c * c);
            final double r = 1.0 / (2.0 * s);
            axis[0] = new Vector3Dd(
                (rotation.get(2, 1) - rotation.get(1, 2)) * r,
                (rotation.get(0, 2) - rotation.get(2, 0)) * r,
                (rotation.get(1, 0) - rotation.get(0, 1)) * r);
        }
    }

    /**
Write VRML ViewPoint node for the given camera position
*/
    private static void writeViewPoint(
        OutputStream outputStream,
        Matrix4x4d modelTransform,
        Camera camera,
        String viewPointName,
        double epsilon) {
        Vector3Dd X;
        Vector3Dd Y;
        Vector3Dd Z;
        Vector3Dd[] viewRotationAxis = {new Vector3Dd()};
        Vector3Dd eyePosition;
        double[] viewRotationAngle = new double[] {0.0};

        X = camera.getLeft().multiply(-1.0); // Right in window
        Y = camera.getUp(); // VRML wants y up
        Z = camera.getFront().multiply(-1.0); // VRML wants Z to point towards viewer

        // Apply model transform (its rotation part)
        final Matrix4x4d modelRotation = modelTransform.withoutTranslation();
        X = modelRotation.multiply(X);
        Y = modelRotation.multiply(Y);
        Z = modelRotation.multiply(Z);

        // Construct view orientation transform and recover axis and angle
        final double[][] orientation = {
            {X.x(), Y.x(), Z.x(), 0.0},
            {X.y(), Y.y(), Z.y(), 0.0},
            {X.z(), Y.z(), Z.z(), 0.0},
            {0.0, 0.0, 0.0, 1.0}
        };
        recoverRotationParameters(new Matrix4x4d(orientation), viewRotationAngle, viewRotationAxis, epsilon);

        // Apply model transform to eye point
        eyePosition = modelRotation.multiply(camera.getPosition());

        // VRML field of view is the full angle of the smaller window side;
        // the camera's is the full vertical angle
        double fieldOfView = camera.getFov() * Math.PI / 180.0;
        final double aspect = camera.getViewportXSize() / camera.getViewportYSize();
        if ( aspect < 1.0 ) {
            fieldOfView = 2.0 * Math.atan(aspect * Math.tan(fieldOfView / 2.0));
        }

        writeFormatted(
            outputStream,
            "Viewpoint {\n  position %g %g %g\n  orientation %g %g %g %g\n  fieldOfView %g\n  description \"%s\"\n}\n\n",
            eyePosition.x(),
            eyePosition.y(),
            eyePosition.z(),
            viewRotationAxis[0].x(),
            viewRotationAxis[0].y(),
            viewRotationAxis[0].z(),
            viewRotationAngle[0],
            fieldOfView,
            viewPointName);
    }

    private static void writeViewPoints(
        Camera camera,
        OutputStream outputStream,
        Matrix4x4d modelTransform,
        double epsilon) {
        Camera localCamera = null;
        int count = 1;
        writeViewPoint(outputStream, modelTransform, camera, "ViewPoint 1", epsilon);
        while ( (localCamera = nextSavedCamera(localCamera)) != null ) {
            count++;
            StringBuilder viewPointNameBuilder = new StringBuilder();
            viewPointNameBuilder.append("ViewPoint ").append(count);
            writeViewPoint(outputStream, modelTransform, localCamera, viewPointNameBuilder.toString(), epsilon);
        }
    }

    private static void writeHeader(
        Camera camera,
        OutputStream outputStream,
        boolean backfaceCulling,
        double epsilon) {
        Vector3Dd[] modelRotationAxis = {new Vector3Dd()};
        double[] modelRotationAngle = new double[] {0.0};

        writeFormatted(outputStream, "#VRML V2.0 utf8\n\n");

        writeFormatted(
            outputStream,
            "WorldInfo {\n  title \"%s\"\n  info [ \"Created using RenderPark (%s)\" ]\n}\n\n",
            "Some nice model",
            RPK_HOME);

        writeFormatted(outputStream, "NavigationInfo {\n type \"WALK\"\n headlight FALSE\n}\n\n");

        Matrix4x4d modelTransform = transformModel(camera, modelRotationAxis, modelRotationAngle, epsilon);
        writeViewPoints(camera, outputStream, modelTransform, epsilon);

        writeFormatted(
            outputStream,
            "Transform {\n  rotation %g %g %g %g\n  children [\n    Shape {\n      geometry IndexedFaceSet {\n",
            modelRotationAxis[0].x(),
            modelRotationAxis[0].y(),
            modelRotationAxis[0].z(),
            modelRotationAngle[0]);

        writeFormatted(outputStream, "\tsolid %s\n", backfaceCulling ? "TRUE" : "FALSE");
    }

    private static void writeTrailer(OutputStream outputStream) {
        writeFormatted(outputStream, "      }\n    }\n  ]\n}\n\n");
    }

    /**
    Writes the vertex positions, four per line
    */
    private static void writeCoordinates(OutputStream outputStream, VrmlFaceSet faceSet) {
        writeFormatted(outputStream, "%s", "\tcoord Coordinate {\n\t  point [ ");
        for ( int i = 0; i < faceSet.getNumberOfVertices(); i++ ) {
            if ( i > 0 ) {
                writeFormatted(outputStream, "%s", ", ");
            }
            if ( (i + 1) % 4 == 0 ) {
                writeFormatted(outputStream, "%s", "\n\t  ");
            }
            final Vector3Dd point = faceSet.getPoint(i);
            writeFormatted(outputStream, "%g %g %g", point.x(), point.y(), point.z());
        }
        writeFormatted(outputStream, "%s", " ] ");
        writeFormatted(outputStream, "%s", "\n\t}\n");
    }

    /**
    Writes the color of each vertex, four per line
    */
    private static void writeColors(OutputStream outputStream, boolean smoothShading, VrmlFaceSet faceSet) {
        if ( !smoothShading ) {
            Logger.reportMessage(null, Logger.WARNING, "", "I assume you want a smooth shaded model ...");
        }
        writeFormatted(outputStream, "\tcolorPerVertex %s\n", "TRUE");
        writeFormatted(outputStream, "%s", "\tcolor Color {\n\t  color [ ");
        for ( int i = 0; i < faceSet.getNumberOfVertices(); i++ ) {
            if ( i > 0 ) {
                writeFormatted(outputStream, "%s", ", ");
            }
            if ( (i + 1) % 4 == 0 ) {
                writeFormatted(outputStream, "%s", "\n\t  ");
            }
            final ColorRgb color = faceSet.getColor(i);
            writeFormatted(outputStream, "%.3g %.3g %.3g", color.getR(), color.getG(), color.getB());
        }
        writeFormatted(outputStream, "%s", " ] ");
        writeFormatted(outputStream, "%s", "\n\t}\n");
    }

    /**
    Writes one entry of the coordIndex list, twenty per line (numberOfWrites
    is a one-element in/out counter)
    */
    private static void writeCoordinateIndex(OutputStream outputStream, int index, int[] numberOfWrites) {
        numberOfWrites[0]++;
        if ( numberOfWrites[0] % 20 == 0 ) {
            writeFormatted(outputStream, "%s", "\n\t  ");
        }
        writeFormatted(outputStream, "%d ", index);
    }

    /**
    Writes the faces: the indices of their vertices, which follow one another in
    the coordinate list, each face closed by -1
    */
    private static void writeCoordinateIndices(OutputStream outputStream, VrmlFaceSet faceSet) {
        int[] numberOfWrites = {0};
        int vertex = 0;
        writeFormatted(outputStream, "%s", "\tcoordIndex [ ");
        for ( int face = 0; face < faceSet.getNumberOfFaces(); face++ ) {
            for ( int i = 0; i < faceSet.getFaceSize(face); i++ ) {
                writeCoordinateIndex(outputStream, vertex, numberOfWrites);
                vertex++;
            }
            writeCoordinateIndex(outputStream, -1, numberOfWrites);
        }
        writeFormatted(outputStream, "%s", " ]\n");
    }

    /**
    @param backfaceCulling true to mark the face set as solid, so that viewers
    may cull its back faces
    @param smoothShading false only to warn that the vertex colors are
    written anyway (the model is always smooth shaded)
    */
    public static void write(
        Camera camera,
        OutputStream outputStream,
        boolean backfaceCulling,
        boolean smoothShading,
        VrmlFaceSet faceSet,
        double epsilon)
    {
        if ( outputStream == null ) {
            return;
        }
        writeHeader(camera, outputStream, backfaceCulling, epsilon);
        writeCoordinates(outputStream, faceSet);
        writeColors(outputStream, smoothShading, faceSet);
        writeCoordinateIndices(outputStream, faceSet);
        writeTrailer(outputStream);
    }
}
