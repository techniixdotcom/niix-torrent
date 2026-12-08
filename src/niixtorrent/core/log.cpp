#include "log.hpp"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <thread>

namespace pt::Core::Log
{
    namespace
    {
        std::mutex g_mutex;
        std::FILE* g_file = nullptr;
        auto const g_start = std::chrono::steady_clock::now();

        const char* Name(Level level)
        {
            switch (level)
            {
            case Level::info:    return "info";
            case Level::warning: return "warning";
            case Level::error:   return "error";
            case Level::fatal:   return "fatal";
            }
            return "";
        }
    }

    void Open(std::filesystem::path const& file)
    {
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);

        std::lock_guard lock(g_mutex);
        if (g_file != nullptr) { std::fclose(g_file); }

#ifdef _WIN32
        g_file = _wfopen(file.c_str(), L"a");
#else
        g_file = std::fopen(file.c_str(), "a");
#endif
    }

    Line::Line(Level level)
        : m_level(level)
    {
    }

    Line::~Line()
    {
        auto now = std::chrono::system_clock::now();
        std::time_t seconds = std::chrono::system_clock::to_time_t(now);
        auto micros = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count() % 1000000;
        auto uptime = std::chrono::duration<double>(std::chrono::steady_clock::now() - g_start).count();

        std::tm t = {};
#ifdef _WIN32
        localtime_s(&t, &seconds);
#else
        localtime_r(&seconds, &t);
#endif

        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &t);

        std::ostringstream thread;
        thread << std::this_thread::get_id();

        std::lock_guard lock(g_mutex);
        if (g_file == nullptr) { return; }

        std::fprintf(g_file, "%s.%06lld [%.3f] [%s] %s: %s\n",
            stamp,
            static_cast<long long>(micros),
            uptime,
            thread.str().c_str(),
            Name(m_level),
            m_stream.str().c_str());
        std::fflush(g_file);
    }
}
