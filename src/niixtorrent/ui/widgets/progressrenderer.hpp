#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <wx/dataview.h>

namespace pt
{
namespace UI
{
namespace Widgets
{
    class ProgressRenderer : public wxDataViewCustomRenderer
    {
    public:
        enum class Kind
        {
            Active,
            Complete,
            Checking,
            Paused,
            Error
        };

        static long Encode(float progress, Kind kind);

        ProgressRenderer();

        bool SetValue(const wxVariant& value) override;
        bool GetValue(wxVariant& value) const override;
        bool Render(wxRect cell, wxDC* dc, int state) override;
        wxSize GetSize() const override;

#if wxUSE_ACCESSIBILITY
        wxString GetAccessibleDescription() const override;
#endif

    private:
        long m_value;
    };
}
}
}
