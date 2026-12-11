#ifndef __WINDOW_GEOMETRY_OPTION__
#define __WINDOW_GEOMETRY_OPTION__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"
#include "vsdk/toolkit/gui/WindowGeometry.h"

/**
An option whose value is a `WindowGeometry` in X11 syntax (`-geometry`)
*/
class WindowGeometryOption : public CommandLineOption {
  private:
    WindowGeometry defaultValue;
    WindowGeometry value;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    WindowGeometryOption(const char *name, const char *description, const WindowGeometry &defaultValue);

    const WindowGeometry &getValue() const;
    const WindowGeometry &getDefaultValue() const;

    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
};

#endif
