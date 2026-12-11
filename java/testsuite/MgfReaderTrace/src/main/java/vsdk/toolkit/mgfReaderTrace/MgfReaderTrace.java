package vsdk.toolkit.mgfReaderTrace;

import java.io.BufferedOutputStream;
import java.io.FileOutputStream;
import java.io.FileDescriptor;
import java.io.IOException;
import java.io.PrintStream;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.mgf.MgfFileIncludeResolver;
import vsdk.toolkit.io.geometry.mgf.MgfReader;
import vsdk.toolkit.io.geometry.mgf.MgfReaderConfiguration;
import vsdk.toolkit.scene.builder.MgfRpkSceneBuilder;

/**
Reads one MGF scene as RenderPark does and writes the trace of the scene
builder calls on standard output (doc/mgfPortsPlan.md, gate G-trace). The
diagnostics of the reader go to standard error, as in RenderPark.
Options, off by default, show what a change of results would do (M5, M6):
-strict (MgfReaderConfiguration.setStrict), -whiteEfficacy and
-notesPhongExponent (the MgfMaterialConverter options of D6 and D7: the
former default "ed" conversion and the MGF notes' Phong exponent).
*/
public class MgfReaderTrace {
    public static void main(String[] argv) throws IOException
    {
        // The reader's defaults: two-sided surfaces allowed, 4 quarter circle
        // divisions, initial material "(default)"
        MgfReaderConfiguration configuration = new MgfReaderConfiguration();
        MgfRpkSceneBuilder rpkBuilder = new MgfRpkSceneBuilder(VSDK.EPSILON);
        // Bytes as the C++ trace writes them: names are read as ISO 8859-1
        PrintStream output = new PrintStream(new BufferedOutputStream(new FileOutputStream(FileDescriptor.out), 1 << 16), false, "ISO-8859-1");
        MgfTraceSceneBuilder traceBuilder = new MgfTraceSceneBuilder(rpkBuilder, output);
        boolean whiteEfficacy = false;
        boolean notesPhongExponent = false;
        int i = 0;
        for ( ; i < argv.length - 1; i++ ) {
            String option = argv[i];
            if ( option.equals("-strict") ) {
                configuration.setStrict(true);
            }
            else if ( option.equals("-whiteEfficacy") ) {
                whiteEfficacy = true;
            }
            else if ( option.equals("-notesPhongExponent") ) {
                notesPhongExponent = true;
            }
            else {
                break;
            }
        }
        if ( argv.length < 1 || i != argv.length - 1 ) {
            System.err.printf("usage: MgfReaderTrace [-strict] [-whiteEfficacy] [-notesPhongExponent] <scene.mgf>\n");
            System.exit(2);
        }
        // Both builders convert: RenderPark's makes the model, the trace's writes it
        rpkBuilder.getMaterialConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
        rpkBuilder.getMaterialConverter().setMgfNotesPhongExponent(notesPhongExponent);
        traceBuilder.getConverter().setEmittanceByColorEfficacy(!whiteEfficacy);
        traceBuilder.getConverter().setMgfNotesPhongExponent(notesPhongExponent);
        String sceneName = argv[argv.length - 1];
        MgfFileIncludeResolver files = new MgfFileIncludeResolver();
        PersistenceElement scene = files.open(sceneName);
        MgfReader.read(scene, sceneName, files, configuration, traceBuilder);
        output.flush();
        if ( scene != null ) {
            scene.close();
        }
        System.exit(0);
    }
}
