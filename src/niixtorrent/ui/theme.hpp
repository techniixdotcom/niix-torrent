#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <string>

#include <wx/colour.h>
#include <wx/font.h>

namespace pt
{
namespace UI
{
    class Theme
    {
    public:
        enum class Mode
        {
            System,
            Dark,
            Light
        };

        static void Initialize(std::string const& themeId);

        static bool IsDark();

        // Surfaces
        static wxColour Background();
        static wxColour Surface();
        static wxColour SurfaceAlt();
        static wxColour Border();
        static wxColour Track();
        static wxColour Selection();

        // Text
        static wxColour Text();
        static wxColour TextMuted();

        // Brand / state colours
        static wxColour Accent();
        static wxColour Info();
        static wxColour Highlight();
        static wxColour AccentEdge();
        static wxColour AccentTint();

        static wxColour TextOn(wxColour const& background);
        static wxColour Error();
        static wxColour Paused();

        static wxFont MonoFont(wxWindow const* window);

        static void Apply(wxWindow* window);

        static wxColour Blend(wxColour const& fg, wxColour const& bg, double alpha);
    };
}
}
