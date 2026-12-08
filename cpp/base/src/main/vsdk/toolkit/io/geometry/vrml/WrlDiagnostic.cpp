#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"

WrlDiagnostic::WrlDiagnostic():
    severity(WRL_ERROR),
    line(0),
    message()
{
}

WrlDiagnostic::WrlDiagnostic(WrlDiagnosticSeverity inSeverity, int inLine, const java::String &inMessage):
    severity(inSeverity),
    line(inLine),
    message(inMessage)
{
}

WrlDiagnosticSeverity
WrlDiagnostic::getSeverity() const
{
    return severity;
}

bool
WrlDiagnostic::isError() const
{
    return severity == WRL_ERROR;
}

int
WrlDiagnostic::getLine() const
{
    return line;
}

const java::String &
WrlDiagnostic::getMessage() const
{
    return message;
}

java::String
WrlDiagnostic::toString() const
{
    return java::String("line ") + java::String::valueOf(line) +
        (severity == WRL_ERROR ? ": error: " : ": warning: ") + message;
}
