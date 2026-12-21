#ifndef __WRL_DIAGNOSTIC__
#define __WRL_DIAGNOSTIC__

#include "java/lang/String.h"

enum WrlDiagnosticSeverity {
    WRL_WARNING,
    WRL_ERROR
};

/**
A problem found while reading a VRML file: its severity, the line where it
was found (1 is the header) and a message. Readers report problems with
these instead of throwing.
*/
class WrlDiagnostic {
  private:
    WrlDiagnosticSeverity severity;
    int line;
    java::String message;

  public:
    // Only used by ArrayList
    WrlDiagnostic();
    WrlDiagnostic(WrlDiagnosticSeverity inSeverity, int inLine, const java::String &inMessage);

    WrlDiagnosticSeverity getSeverity() const;
    bool isError() const;
    int getLine() const;
    const java::String &getMessage() const;
    /// "line 12: error: message"
    java::String toString() const;
};

#endif
