#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"

CommandLineParseResult::CommandLineParseResult():
    status(OK),
    diagnostics(),
    operands(),
    keptArguments(),
    keptArgumentIndices()
{
}

CommandLineParseResult::ParseStatus
CommandLineParseResult::getStatus() const {
    return status;
}

void
CommandLineParseResult::setStatus(ParseStatus newStatus) {
    status = newStatus;
}

CommandLineDiagnostics &
CommandLineParseResult::getDiagnostics() {
    return diagnostics;
}

const CommandLineDiagnostics &
CommandLineParseResult::getDiagnostics() const {
    return diagnostics;
}

int
CommandLineParseResult::getOperandCount() const {
    return (int)(operands.size());
}

const String &
CommandLineParseResult::getOperand(int index) const {
    return operands.get(index);
}

void
CommandLineParseResult::addOperand(const String &operand) {
    operands.add(operand);
}

int
CommandLineParseResult::getKeptArgumentCount() const {
    return (int)(keptArguments.size());
}

const String &
CommandLineParseResult::getKeptArgument(int index) const {
    return keptArguments.get(index);
}

void
CommandLineParseResult::addKeptArgument(const String &argument, int argumentIndex) {
    keptArguments.add(argument);
    keptArgumentIndices.add(argumentIndex);
}

void
CommandLineParseResult::writeRemainingArguments(int *argc, char **argv) const {
    int count = 1;
    int i;
    for ( i = 0; i < keptArgumentIndices.size(); i++ ) {
        const int index = keptArgumentIndices.get(i);
        if ( index > 0 && index < *argc ) {
            // Indices grow, so the copy never overwrites an argument still to be moved
            argv[count] = argv[index];
            count++;
        }
    }
    for ( i = count; i < *argc; i++ ) {
        argv[i] = NULL;
    }
    *argc = count;
}
