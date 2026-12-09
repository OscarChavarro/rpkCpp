package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;

public class _MgfObjectNameSupport {
    /**
    Hierarchical object names tracking
    */
    public static void mgfObjectNewSurface(_MgfReaderState state)
    {
        state.getGeometry().getSceneBuilder().beginSurface();
        state.getGeometry().setInSurface(true);
    }

    /**
    Handle an object entity statement
    */
    private static int handleObject2Entity(ArrayList<String> av, _MgfReaderState state)
    {
        int ac = av.size();
        if ( ac == 1 ) {
            // Just pop top object
            return state.getObjects().popName();
        }
        if ( ac != 2 ) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if ( !_MgfTokenValidator.isName(av.get(1)) ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return state.getObjects().pushName(av.get(1));
    }

    /**
    Ends the current surface, named after the current object name, which is
    cleared when the builder keeps the surface
    */
    public static void mgfObjectSurfaceDone(_MgfReaderState state)
    {
        if ( state.getGeometry().getSceneBuilder().endSurface(state.getGeometry().getCurrentObjectName()) ) {
            state.getGeometry().setCurrentObjectName("");
        }
        state.getGeometry().setInSurface(false);
    }

    /**
    Reports each object still open at the end of the input as an error, innermost
    first, and closes it as an "o" line would: the geometry read is kept, as
    after any other error of the input
    */
    public static void closeObjectsOpenAtEnd(_MgfReaderState state)
    {
        ArrayList<String> endOfObject = new ArrayList<String>();
        endOfObject.add("o");
        while ( state.getObjects().getNumberOfOpenObjects() > 0 ) {
            String message = String.format(
                "Object '%s' is not closed at the end of the file",
                state.getObjects().getInnermostName());
            _MgfEntityControl.doError(message, state);
            _MgfObjectNameSupport.handleObjectEntity(endOfObject, state);
        }
    }

    /**
    Handle an object entity statement
    */
    public static int handleObjectEntity(ArrayList<String> argv, _MgfReaderState state)
    {
        MgfSceneBuilder builder = state.getGeometry().getSceneBuilder();
        if ( argv.size() > 1 ) {
            // Beginning of a new object. As in RenderPark's reader, its name goes to the
            // surface ended here or, when the builder drops that surface, to the
            // next surface kept
            if ( state.getGeometry().isInSurface() ) {
                state.getGeometry().setCurrentObjectName(argv.get(1));
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            if ( !builder.beginObject() ) {
                _MgfEntityControl.doError("Objects are nested too deep for the scene builder", state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
        }
        else {
            // End of object definition
            if ( state.getGeometry().isInSurface() ) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            int result = builder.endObject();
            if ( result == MgfSceneBuilder.OBJECT_STACK_UNDERFLOW ) {
                _MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", state);
            }
            else if ( result == MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY ) {
                _MgfObjectNameSupport.mgfObjectNewSurface(state);
            }
        }
        return _MgfObjectNameSupport.handleObject2Entity(argv, state);
    }
}
