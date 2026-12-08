#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <string>

#include <wx/bmpbndl.h>
#include <wx/iconbndl.h>

namespace pt
{
namespace UI
{
    class Icons
    {
    public:
        static wxIconBundle const& App();

        static wxBitmap AppBitmap(int size);

        static wxBitmapBundle Glyph(std::string const& name, wxSize const& size, wxColour const& colour);
    };
}
}
