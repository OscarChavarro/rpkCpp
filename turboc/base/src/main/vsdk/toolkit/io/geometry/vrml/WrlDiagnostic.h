#ifndef __WRL_DIAGNOSTIC__
#define __WRL_DIAGNOSTIC__

#include "vsdk/toolkit/common/VSDK.h"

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
    String message;

  public:
    // Only used by ArrayList
    WrlDiagnostic();
    WrlDiagnostic(WrlDiagnosticSeverity inSeverity, int inLine, const String &inMessage);

    WrlDiagnosticSeverity getSeverity() const;
    BOOLEAN isError() const;
    int getLine() const;
    const String &getMessage() const;
    /// "line 12: error: message"
    String toString() const;
};

#endif
