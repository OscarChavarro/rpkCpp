import { Logger } from "../../../common/logging/Logger.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import { MgfColor } from "./MgfColor.js";
import { MgfError } from "./MgfError.js";
import { MgfIncludeResolver } from "./MgfIncludeResolver.js";
import { MgfReader } from "./MgfReader.js";
import { _MgfColorEntitySupport } from "./_MgfColorEntitySupport.js";
import { _MgfEntity } from "./_MgfEntity.js";
import { _MgfMaterialEntitySupport } from "./_MgfMaterialEntitySupport.js";
import { _MgfObjectNameSupport } from "./_MgfObjectNameSupport.js";
import type { _MgfReaderState } from "./_MgfReaderState.js";
import { _MgfTransformationSupport } from "./_MgfTransformationSupport.js";
import { _MgfVertexFaceEntitySupport } from "./_MgfVertexFaceEntitySupport.js";

export class _MgfEntityControl {
    private constructor() {}

    public static doError(errmsg: string, state: _MgfReaderState): void {
        const input = state.getInputs().getCurrent()!;
        Logger.reportMessage(null, Logger.ERROR, "", `${input.getFileName()} line ${input.getLineNumber()}: ${errmsg}`);
    }

    public static doWarning(errmsg: string, state: _MgfReaderState): void {
        state.warning(errmsg);
    }

    /**
    Pass entity to its handler. Comments and unknown entities are ignored; "ies"
    is skipped with a warning
    */
    public static mgfHandle(arguments_: ArrayList<string>, state: _MgfReaderState): number {
        switch (_MgfEntity.number(arguments_.get(0))) {
            case _MgfEntity.COLOR:
            case _MgfEntity.CXY:
            case _MgfEntity.C_MIX:
                return _MgfColorEntitySupport.handleColorEntity(arguments_, state);
            case _MgfEntity.C_SPEC:
            case _MgfEntity.CCT: {
                // A spectrum is converted at once to the xy chromaticity the materials use
                const status = _MgfColorEntitySupport.handleColorEntity(arguments_, state);
                if (status === MgfError.MGF_OK) {
                    state.getColors().getCurrentColor()!.fixColorRepresentation(MgfColor.XY_IS_SET);
                }
                return status;
            }
            case _MgfEntity.MGF_MATERIAL:
            case _MgfEntity.SIDES:
            case _MgfEntity.RD:
            case _MgfEntity.TD:
            case _MgfEntity.ED:
            case _MgfEntity.RS:
            case _MgfEntity.TS:
            case _MgfEntity.IR:
                return _MgfMaterialEntitySupport.handleMaterialEntity(arguments_, state);
            case _MgfEntity.VERTEX:
            case _MgfEntity.MGF_POINT:
            case _MgfEntity.MGF_NORMAL:
                return _MgfVertexFaceEntitySupport.handleVertexEntity(arguments_, state);
            case _MgfEntity.FACE:
                return _MgfVertexFaceEntitySupport.handleFaceEntity(arguments_, state);
            case _MgfEntity.SPHERE:
            case _MgfEntity.TORUS:
            case _MgfEntity.CYLINDER:
            case _MgfEntity.RING:
            case _MgfEntity.CONE:
            case _MgfEntity.PRISM:
                return _MgfVertexFaceEntitySupport.handleSurfaceEntity(arguments_, state);
            case _MgfEntity.TRANSFORM:
                return _MgfTransformationSupport.handleTransformationEntity(arguments_, state);
            case _MgfEntity.OBJECT:
                return _MgfObjectNameSupport.handleObjectEntity(arguments_, state);
            case _MgfEntity.INCLUDE:
                return MgfReader.handleIncludedFile(arguments_, state);
            case _MgfEntity.IES:
                _MgfEntityControl.doWarning("ies entity not supported, skipped", state);
                return MgfError.MGF_OK;
            default:
                return MgfError.MGF_OK;
        }
    }

    /**
    Opens the file of an "i" entity, named relative to the file that includes it
    */
    public static mgfOpen(includedName: string, state: _MgfReaderState): number {
        let fileName = includedName;
        const current = state.getInputs().getCurrent();
        if (current !== null) {
            fileName = MgfIncludeResolver.resolve(includedName, current.getFileName());
        }
        const resolver = state.getInputs().getIncludeResolver();
        const source = resolver !== null ? resolver.open(fileName) : null;
        if (source === null) {
            return MgfError.MGF_ERROR_CAN_NOT_OPEN_INPUT_FILE;
        }
        state.getInputs().push(fileName, source, true);
        return MgfError.MGF_OK;
    }
}
