#ifndef __CAMERA_OPTIONS__
#define __CAMERA_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/Vector3DdOption.h"
#include "vsdk/toolkit/environment/camera/Camera.h"

/**
The view of the images
*/
class CameraOptions : public CommandLineOptionGroup {
  private:
    static const double DEFAULT_FIELD_OF_VIEW;

    Vector3DdOption position;
    Vector3DdOption focus;
    Vector3DdOption up;
    DoubleOption fieldOfView;

  public:
    CameraOptions();

    /**
    @return empty when the view is valid; else the problem (a position
    equal to the focus, or an up direction parallel to the view)
    */
    java::String checkView(double epsilon) const;

    /**
    Sets the view on the camera, for images `imageWidth` x `imageHeight`
    pixels; the view must be valid (`checkView`)
    */
    void applyTo(Camera *camera, int imageWidth, int imageHeight) const;
};

#endif
