#pragma once

namespace pt
{
namespace Core
{
    class AutoStart
    {
    public:
        static bool IsEnabled();
        static void SetEnabled(bool enabled);
    };
}
}
