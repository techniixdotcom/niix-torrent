#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace pt
{
    class Utils
    {
    public:
        static void openAndSelect(std::filesystem::path path);

        static std::wstring toHumanFileSize(int64_t bytes);

        static std::string toStdString(std::wstring const& input);
        static std::wstring toStdWString(std::string const& input);

        static std::string toUtf8(std::filesystem::path const& path);
        static std::filesystem::path fromUtf8(std::string const& utf8);

        static std::filesystem::path executablePath();

        static double freeDiskSpaceRatio(std::filesystem::path const& path);
    };
}
