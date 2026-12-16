import { Logger } from "../../../common/logging/Logger.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { MgfError } from "./MgfError.js";
import type { MgfIncludeResolver } from "./MgfIncludeResolver.js";
import type { MgfReaderConfiguration } from "./MgfReaderConfiguration.js";
import type { MgfSceneBuilder } from "./MgfSceneBuilder.js";
import { _MgfColorEntitySupport } from "./_MgfColorEntitySupport.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfEntityControl } from "./_MgfEntityControl.js";
import { _MgfMaterialEntitySupport } from "./_MgfMaterialEntitySupport.js";
import { _MgfObjectNameSupport } from "./_MgfObjectNameSupport.js";
import { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfVertexFaceEntitySupport } from "./_MgfVertexFaceEntitySupport.js";

/**
Reader of MGF scenes (doc/references/mgfFileFormatSpecs/). It reads lines
from a `PersistenceElement`, splits each line into words and gives each
entity to its handler (_MgfEntityControl.mgfHandle). An "i" entity reads the
included file through the same loop, inside a transform when it has one.
The scene goes to a `MgfSceneBuilder`, in input order.
*/
export class MgfReader {
    // The separators of the words: Java's StringTokenizer(" \t\r\n\f\u000B")
    private static readonly WORD_SEPARATORS = /[ \t\r\n\f\v]+/;

    private constructor() {}

    /**
    Parse current input line
    */
    private static parseCurrentLine(state: _MgfReaderState): number {
        // The words of the line are local to each call: the lines of an included
        // file are parsed while the words of its "i" entity are still in use
        const words = new ArrayList<string>();
        // Copy line, removing the continuations
        let buffer = "";
        const inputLine = state.getInputs().getCurrent()!.getInputLine();
        for (let i = 0; i < inputLine.length; i++) {
            const current = inputLine.charAt(i);
            if (current === "\\" && i + 1 < inputLine.length && inputLine.charAt(i + 1) === "\n") {
                i++;
                continue;
            }
            buffer += current;
        }
        for (const word of buffer.split(MgfReader.WORD_SEPARATORS)) {
            if (word.length > 0) {
                words.add(word);
            }
        }
        if (words.isEmpty()) {
            // No words in line
            return MgfError.MGF_OK;
        }
        return _MgfEntityControl.mgfHandle(words, state);
    }

    public static handleIncludedFile(av: ArrayList<string>, state: _MgfReaderState): number {
        const ac = av.size();
        // Entity "xf arguments...", the transform arguments of the include
        const transformArgument = new ArrayList<string>();
        const transformClose = new ArrayList<string>();
        const originTransform = state.getTransforms().getCurrent();
        if (ac < 2) {
            return MgfError.MGF_ERROR_WRONG_NUMBER_OF_ARGUMENTS;
        }
        let rv = _MgfEntityControl.mgfOpen(av.get(1), state);
        if (rv !== MgfError.MGF_OK) {
            return rv;
        }
        const included = state.getInputs().getCurrent()!;
        if (ac > 2) {
            transformArgument.add(_MgfEntity.name(_MgfEntity.TRANSFORM));
            transformClose.add(_MgfEntity.name(_MgfEntity.TRANSFORM));
            for (let i = 1; i < ac - 1; i++) {
                transformArgument.add(av.get(i + 1));
            }
            rv = _MgfEntityControl.mgfHandle(transformArgument, state);
            if (rv !== MgfError.MGF_OK) {
                state.getInputs().pop();
                return rv;
            }
        }
        do {
            while (state.getInputs().getCurrent()!.readNextLine()) {
                rv = MgfReader.parseCurrentLine(state);
                if (rv !== MgfError.MGF_OK) {
                    Logger.reportMessage(
                        null,
                        Logger.ERROR,
                        "handleIncludedFile",
                        `${included.getFileName()}: ${included.getLineNumber()}: ${MgfError.message(rv)}:\n${included.getInputLine()}`,
                    );
                    state.getInputs().pop();
                    return MgfError.MGF_ERROR_IN_INCLUDED_FILE;
                }
            }
            if (ac > 2) {
                rv = _MgfEntityControl.mgfHandle(transformClose, state);
                if (rv !== MgfError.MGF_OK) {
                    state.getInputs().pop();
                    return rv;
                }
            }
        } while (state.getTransforms().getCurrent() !== originTransform);
        state.getInputs().pop();
        return MgfError.MGF_OK;
    }

    /**
    Reads one MGF stream; included files come from the resolver.
    @param source the scene, positioned at its start (not owned)
    @param sourceName the name of the scene, for diagnostics and to resolve
    the names of included files
    @param includes opens the files of "i" entities; null when there is
    none (an "i" entity is then an error)
    @return MGF_OK or the first error, already reported
    */
    public static read(
        source: PersistenceElement | null,
        sourceName: string,
        includes: MgfIncludeResolver | null,
        configuration: MgfReaderConfiguration,
        builder: MgfSceneBuilder,
    ): number {
        if (configuration.getLightQuarterCircleDivs() <= 0) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "",
                `Number of quarter circle divisions of the lights (${configuration.getLightQuarterCircleDivs()}) should be positive`,
            );
        }
        if (configuration.getReflectorQuarterCircleDivs() <= 0) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "",
                `Number of quarter circle divisions of the reflectors (${configuration.getReflectorQuarterCircleDivs()}) should be positive`,
            );
        }
        if (source === null) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "",
                `${sourceName}: ${MgfError.message(MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE)}`,
            );
            return MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE;
        }
        const state = new _MgfReaderState(configuration, includes, builder);
        builder.beginScene();
        _MgfObjectNameSupport.mgfObjectNewSurface(state);
        state.getInputs().push(sourceName, source, false);
        let status = MgfError.MGF_OK;
        while (status === MgfError.MGF_OK) {
            if (!state.getInputs().getCurrent()!.readNextLine()) {
                break;
            }
            status = MgfReader.parseCurrentLine(state);
            if (status !== MgfError.MGF_OK) {
                _MgfEntityControl.doError(MgfError.message(status), state);
            }
        }
        if (status === MgfError.MGF_OK) {
            _MgfObjectNameSupport.closeObjectsOpenAtEnd(state);
        }
        while (state.getInputs().getCurrent() !== null) {
            state.getInputs().pop();
        }
        _MgfColorEntitySupport.initColorContextTables(state);
        _MgfVertexFaceEntitySupport.initGeometryContextTables(state);
        _MgfMaterialEntitySupport.initMaterialContextTables(state);
        if (state.getGeometry().isInSurface()) {
            _MgfObjectNameSupport.mgfObjectSurfaceDone(state);
        }
        builder.endScene();
        return status;
    }
}
