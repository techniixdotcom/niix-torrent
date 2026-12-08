#pragma once

#include <cstddef>

namespace pt::Core
{
    struct EmbeddedResource
    {
        const char* name;
        const unsigned char* data;
        std::size_t size;
    };

    const EmbeddedResource* EmbeddedIcons();
    const EmbeddedResource* EmbeddedLanguages();
    const EmbeddedResource* EmbeddedMigrations();
}
