import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfError } from "./MgfError.js";
import { MgfSceneBuilder } from "./MgfSceneBuilder.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

export class _MgfObjectNameSupport {
    private constructor() {}

    /**
    Hierarchical object names tracking
    */
    public static mgfObjectNewSurface(state: _MgfReaderState): void {
        state.getGeometry().getSceneBuilder().beginSurface();
        state.getGeometry().setInSurface(true);
    }

    /**
    Handle an object entity statement
    */
    private static handleObject2Entity(av: ArrayList<string>, state: _MgfReaderState): number {
        const ac = av.size();
        if (ac === 1) {
            // Just pop top object
            return state.getObjects().popName();
        }
        if (ac !== 2) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        if (!_MgfTokenValidator.isName(av.get(1))) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        return state.getObjects().pushName(av.get(1));
    }

    /**
    Ends the current surface, named after the current object name, which is
    cleared when the builder keeps the surface
    */
    public static mgfObjectSurfaceDone(state: _MgfReaderState): void {
        if (state.getGeometry().getSceneBuilder().endSurface(state.getGeometry().getCurrentObjectName())) {
            state.getGeometry().setCurrentObjectName("");
        }
        state.getGeometry().setInSurface(false);
    }

    /**
    Reports each object still open at the end of the input as an error, innermost
    first, and closes it as an "o" line would: the geometry read is kept, as
    after any other error of the input
    */
    public static closeObjectsOpenAtEnd(state: _MgfReaderState): void {
        const endOfObject = new ArrayList<string>();
        endOfObject.add("o");
        while (state.getObjects().getNumberOfOpenObjects() > 0) {
            const message = `Object '${state.getObjects().getInnermostName()}' is not closed at the end of the file`;
            _MgfEntityControl.doError(message, state);
            _MgfObjectNameSupport.handleObjectEntity(endOfObject, state);
        }
    }

    /**
    Handle an object entity statement
    */
    public static handleObjectEntity(argv: ArrayList<string>, state: _MgfReaderState): number {
        const builder = state.getGeometry().getSceneBuilder();
        if (argv.size() > 1) {
            // Beginning of a new object. As in RenderPark's reader, its name goes to the
            // surface ended here or, when the builder drops that surface, to the
            // next surface kept
            if (state.getGeometry().isInSurface()) {
                state.getGeometry().setCurrentObjectName(argv.get(1));
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            if (!builder.beginObject()) {
                _MgfEntityControl.doError("Objects are nested too deep for the scene builder", state);
            }
            _MgfObjectNameSupport.mgfObjectNewSurface(state);
        } else {
            // End of object definition
            if (state.getGeometry().isInSurface()) {
                _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
            }
            const result = builder.endObject();
            if (result === MgfSceneBuilder.OBJECT_STACK_UNDERFLOW) {
                _MgfEntityControl.doError("Object stack underflow ... unbalanced 'o' contexts?", state);
            } else if (result === MgfSceneBuilder.OBJECT_CLOSED_WITH_GEOMETRY) {
                _MgfObjectNameSupport.mgfObjectNewSurface(state);
            }
        }
        return _MgfObjectNameSupport.handleObject2Entity(argv, state);
    }
}
