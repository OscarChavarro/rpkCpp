#include "vsdk/toolkit/common/commandLineOptions/OptionParser.h"
#include "options/OptionsGroupBatch.h"

BatchOptions OptionsGroupBatch::batchOptionsState;

void
OptionsGroupBatch::parse(
    int *argc,
    char **argv,
    BatchOptions &batchOptions)
{
    OptionsGroupBatch::batchParseOptions(argc, argv, &batchOptions);
}

void
OptionsGroupBatch::setIntTrue(int &value) {
    value = 1;
}

void
OptionsGroupBatch::batchParseOptions(
        int *argc,
        char **argv,
        BatchOptions *options)
{
    TypedOption<int> iterationsOpt = {"-iterations", &batchOptionsState.iterations, 1, nullptr, nullptr};
    TypedOption<const char *> radianceImageOpt = {"-radiance-image-savefile", &batchOptionsState.radianceImageFileNameFormat, 1, nullptr, nullptr};
    TypedOption<const char *> radianceModelOpt = {"-radiance-model-savefile", &batchOptionsState.radianceModelFileNameFormat, 1, nullptr, nullptr};
    TypedOption<int> saveModuloOpt = {"-save-modulo", &batchOptionsState.saveModulo, 1, nullptr, nullptr};
    TypedOption<int> saveLastOnlyOpt = {"-save-last-only", &batchOptionsState.saveLastOnly, 0, OptionsGroupBatch::setIntTrue, nullptr};
    TypedOption<const char *> raytracingImageOpt = {"-raytracing-image-savefile", &batchOptionsState.raytracingImageFileName, 1, nullptr, nullptr};
    TypedOption<int> timingsOpt = {"-timings", &batchOptionsState.timings, 0, OptionsGroupBatch::setIntTrue, nullptr};
    OptionBase batchCommandLineOptions[] = {
        REGISTER_OPTION(int, iterationsOpt, 3),
        REGISTER_OPTION(const char *, radianceImageOpt, 12),
        REGISTER_OPTION(const char *, radianceModelOpt, 12),
        REGISTER_OPTION(int, saveModuloOpt, 8),
        REGISTER_OPTION(int, saveLastOnlyOpt, 8),
        REGISTER_OPTION(const char *, raytracingImageOpt, 14),
        REGISTER_OPTION(int, timingsOpt, 3)
    };
    OptionGroup batchGroups[] = {
        OptionGroup("batch", batchCommandLineOptions, 7)
    };

    batchOptionsState = *options;
    OptionParser<OptionBase>::parse(argc, argv, batchGroups, 1);
    *options = batchOptionsState;
}
