#include "app/RpkApplication.h"

int
main(int argc, char *argv[]) {
    RpkApplication * const application = new RpkApplication(VSDK::EPSILON);
    const int result = application->entryPoint(argc, argv, VSDK::EPSILON);
    delete application;
    return result;
}
