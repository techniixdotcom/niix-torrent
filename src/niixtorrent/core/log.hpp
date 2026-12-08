#pragma once

#include <filesystem>
#include <sstream>

#define LOG(level) ::pt::Core::Log::Line(::pt::Core::Log::Level::level)

namespace pt::Core::Log
{
    enum class Level
    {
        info,
        warning,
        error,
        fatal
    };

    void Open(std::filesystem::path const& file);

    class Line
    {
    public:
        explicit Line(Level level);
        ~Line();

        template<typename T>
        Line& operator<<(T const& value)
        {
            m_stream << value;
            return *this;
        }

    private:
        Level m_level;
        std::ostringstream m_stream;
    };
}
