#pragma once

#include <filesystem>
#include <memory>
#include <string>

namespace pt::Core
{
    class Environment
    {
    public:
        static std::shared_ptr<Environment> Create();

        std::filesystem::path GetApplicationDataPath();
        std::string GetCurrentLocale();
        std::filesystem::path GetDatabaseFilePath();

    private:
        Environment() = default;

        std::filesystem::path GetLogFilePath();
    };
}
