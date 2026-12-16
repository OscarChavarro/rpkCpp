#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfColorEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntityControl.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexFaceEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialEntitySupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectNameSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformationSupport.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReader.h"

/**
Parse current input line
*/
int
MgfReader::parseCurrentLine(_MgfReaderState *state) {
    // The words of the line are local to each call: the lines of an included
    // file are parsed while the words of its "i" entity are still in use
    ArrayList<String> words;

    // Copy line, removing the continuations
    StringBuilder buffer;
    const String &inputLine = state->getInputs().getCurrent()->getInputLine();
    for ( int i = 0; i < inputLine.length(); i++ ) {
        const char current = inputLine.charAt(i);
        if ( current == '\\' && i + 1 < inputLine.length() && inputLine.charAt(i + 1) == '\n' ) {
            i++;
            continue;
        }
        buffer.append(current);
    }

    StringTokenizer tokenizer(buffer.toString(), " \t\r\n\f\v");
    while ( tokenizer.hasMoreTokens() ) {
        words.add(tokenizer.nextToken());
    }
    if ( words.isEmpty() ) {
        // No words in line
        return MgfError::MGF_OK;
    }
    return _MgfEntityControl::mgfHandle(words, state);
}

int
MgfReader::handleIncludedFile(const ArrayList<String> &av, _MgfReaderState *state) {
    const int ac = (int)(av.size());
    // Entity "xf arguments...", the transform arguments of the include
    ArrayList<String> transformArgument;
    ArrayList<String> transformClose;
    const _MgfTransformContext *originTransform = state->getTransforms().getCurrent();

    if ( ac < 2 ) {
        return MgfError::MGF_ERROR_WRONG_NUMBER_OF_ARGS;
    }

    int rv = _MgfEntityControl::mgfOpen(av.get(1), state);
    if ( rv != MgfError::MGF_OK ) {
        return rv;
    }
    const _MgfInput *included = state->getInputs().getCurrent();
    if ( ac > 2 ) {
        transformArgument.add(_MgfEntity::name(_MgfEntity::TRANSFORM));
        transformClose.add(_MgfEntity::name(_MgfEntity::TRANSFORM));
        for ( int i = 1; i < ac - 1; i++ ) {
            transformArgument.add(av.get(i + 1));
        }
        rv = _MgfEntityControl::mgfHandle(transformArgument, state);
        if ( rv != MgfError::MGF_OK ) {
            state->getInputs().pop();
            return rv;
        }
    }
    do {
        while ( state->getInputs().getCurrent()->readNextLine() ) {
            rv = parseCurrentLine(state);
            if ( rv != MgfError::MGF_OK ) {
                // C++ port note: no String::format: the message is concatenated
                Logger::reportMessage("MgfReader", Logger::ERROR, "handleIncludedFile",
                    included->getFileName() + ": " + String::valueOf(included->getLineNumber()) + ": " +
                    MgfError::message(rv) + ":\n" + included->getInputLine());
                state->getInputs().pop();
                return MgfError::MGF_ERROR_IN_INCLUDED_FILE;
            }
        }
        if ( ac > 2 ) {
            rv = _MgfEntityControl::mgfHandle(transformClose, state);
            if ( rv != MgfError::MGF_OK ) {
                state->getInputs().pop();
                return rv;
            }
        }
    } while ( state->getTransforms().getCurrent() != originTransform );
    state->getInputs().pop();
    return MgfError::MGF_OK;
}

int
MgfReader::read(
    PersistenceElement *source,
    const String &sourceName,
    MgfIncludeResolver *includes,
    const MgfReaderConfiguration &configuration,
    MgfSceneBuilder *builder)
{
    if ( configuration.getLightQuarterCircleDivs() <= 0 ) {
        // C++ port note: no String::format: the messages are concatenated
        Logger::reportMessage("MgfReader", Logger::ERROR, "", String("Number of quarter circle divisions of the lights (") + String::valueOf(configuration.getLightQuarterCircleDivs()) + ") should be positive");
    }
    if ( configuration.getReflectorQuarterCircleDivs() <= 0 ) {
        Logger::reportMessage("MgfReader", Logger::ERROR, "", String("Number of quarter circle divisions of the reflectors (") + String::valueOf(configuration.getReflectorQuarterCircleDivs()) + ") should be positive");
    }
    if ( source == NULL ) {
        Logger::reportMessage("MgfReader", Logger::ERROR, "", sourceName + ": " +
            MgfError::message(MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT));
        return MgfError::MGF_ERROR_CAN_NOT_OPEN_INPUT;
    }

    _MgfReaderState state(configuration, includes, builder);
    builder->beginScene();

    _MgfObjectNameSupport::mgfObjectNewSurface(&state);

    state.getInputs().push(sourceName, source, FALSE);
    int status = MgfError::MGF_OK;
    while ( status == MgfError::MGF_OK ) {
        if ( !state.getInputs().getCurrent()->readNextLine() ) {
            break;
        }
        status = parseCurrentLine(&state);
        if ( status != MgfError::MGF_OK ) {
            _MgfEntityControl::doError(MgfError::message(status), &state);
        }
    }
    if ( status == MgfError::MGF_OK ) {
        _MgfObjectNameSupport::closeObjectsOpenAtEnd(&state);
    }
    while ( state.getInputs().getCurrent() != NULL ) {
        state.getInputs().pop();
    }
    _MgfColorEntitySupport::initColorContextTables(&state);
    _MgfVertexFaceEntitySupport::initGeometryContextTables(&state);
    _MgfMaterialEntitySupport::initMaterialContextTables(&state);

    if ( state.getGeometry().isInSurface() ) {
        _MgfObjectNameSupport::mgfObjectSurfaceDone(&state);
    }
    builder->endScene();
    return status;
}
