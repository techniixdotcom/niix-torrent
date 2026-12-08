#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <vector>

#include <wx/simplebook.h>

namespace pt::UI::Widgets
{
    class TabBar : public wxControl
    {
    public:
        TabBar(wxWindow* parent, wxWindowID id, wxOrientation orientation = wxHORIZONTAL);

        int AddTab(wxString const& label);
        void SetSelection(int index);
        int GetSelection() const { return m_selection; }
        size_t GetTabCount() const { return m_tabs.size(); }

    protected:
        wxSize DoGetBestClientSize() const override;
        bool AcceptsFocusFromKeyboard() const override { return true; }

    private:
        struct Tab
        {
            wxString label;
            wxRect rect;
        };

        void LayoutTabs();
        int HitTest(wxPoint const& pt) const;
        void Select(int index);

        void OnPaint(wxPaintEvent&);
        void OnSize(wxSizeEvent&);
        void OnMouseMove(wxMouseEvent&);
        void OnMouseLeave(wxMouseEvent&);
        void OnLeftDown(wxMouseEvent&);
        void OnKeyDown(wxKeyEvent&);
        void OnFocus(wxFocusEvent&);

        wxOrientation m_orientation;
        std::vector<Tab> m_tabs;
        int m_selection;
        int m_hover;
    };

    class TabBook : public wxPanel
    {
    public:
        TabBook(wxWindow* parent, wxWindowID id);

        wxWindow* GetPageParent() const { return m_book; }

        void AddPage(wxWindow* page, wxString const& label, bool select = false);
        int GetSelection() const { return m_book->GetSelection(); }
        void SetSelection(int index);

    private:
        TabBar* m_bar;
        wxSimplebook* m_book;
    };
}
