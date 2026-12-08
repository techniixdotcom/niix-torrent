#pragma once

namespace pt::BuildInfo
{
    const char* commitish();
    const char* version();
    int versionMajor();
    int versionMinor();
    int versionPatch();
}
