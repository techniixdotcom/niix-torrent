#pragma once

#include <memory>

#include <wx/event.h>
#include <wx/webrequest.h>

namespace pt::Core
{
    class Configuration;
}

namespace pt::UI
{
    class UpdateChecker : public wxEvtHandler
    {
    public:
        UpdateChecker(wxWindow* parent, std::shared_ptr<Core::Configuration> cfg);

        void Check(bool manual);

    private:
        void OnStateChanged(wxWebRequestEvent& evt);
        void ShowUpdate(std::string const& version, std::string const& url);

        wxWindow* m_parent;
        std::shared_ptr<Core::Configuration> m_cfg;
        wxWebRequest m_request;
        bool m_manual = false;
    };
}
