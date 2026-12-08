#pragma once

#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <vector>

#include <wx/persist/window.h>

#include "../torrentlistview.hpp"

namespace pt
{
namespace UI
{
namespace Persistence
{
    class PersistentTorrentListView : public wxPersistentWindow<TorrentListView>
    {
    public:
        struct Layout
        {
            std::vector<int>  models;
            std::vector<bool> hidden;
            std::vector<int>  widths;
            int  sortIndex = -1;
            bool sortAscending = false;
        };

        PersistentTorrentListView(TorrentListView* lv);
        virtual wxString GetKind() const wxOVERRIDE;

        bool LoadLayout(Layout& layout);

    protected:
        bool Restore() wxOVERRIDE;
        void Save() const wxOVERRIDE;

    private:
        TorrentListView* m_tlv;
    };
}
}
}

pt::UI::Persistence::PersistentTorrentListView* wxCreatePersistentObject(pt::UI::TorrentListView* pdvc);
