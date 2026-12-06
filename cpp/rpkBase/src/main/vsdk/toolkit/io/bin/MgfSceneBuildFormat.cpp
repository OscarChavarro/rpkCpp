#include "vsdk/toolkit/io/bin/MgfSceneBuildFormat.h"

const unsigned char MgfSceneBuildFormat::MAGIC[16] = {
    'R', 'P', 'K', '_', 'M', 'G', 'F', '_',
    'B', 'U', 'I', 'L', 'D', 0, 0, 0
};

const unsigned char MgfSceneBuildFormat::MODEL_SNAPSHOT_MAGIC[16] = {
    'R', 'P', 'K', '_', 'M', 'G', 'F', '_',
    'B', 'I', 'N', '_', '1', 0, 0, 0
};
