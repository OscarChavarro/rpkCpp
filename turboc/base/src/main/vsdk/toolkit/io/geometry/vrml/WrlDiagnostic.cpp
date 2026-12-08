#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"

WrlDiagnostic::WrlDiagnostic():
    severity(WRL_ERROR),
    line(0),
    message()
{
}

WrlDiagnostic::WrlDiagnostic(WrlDiagnosticSeverity inSeverity, int inLine, const String &inMessage):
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

BOOLEAN
WrlDiagnostic::isError() const
{
    return severity == WRL_ERROR;
}

int
WrlDiagnostic::getLine() const
{
    return line;
}

const String &
WrlDiagnostic::getMessage() const
{
    return message;
}

String
WrlDiagnostic::toString() const
{
    return String("line ") + String::valueOf(line) +
        (severity == WRL_ERROR ? ": error: " : ": warning: ") + message;
}
