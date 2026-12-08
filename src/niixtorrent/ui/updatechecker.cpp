#include "updatechecker.hpp"

#include <array>
#include <cstdio>

#include <nlohmann/json.hpp>
#include <wx/msgdlg.h>
#include <wx/richmsgdlg.h>
#include <wx/utils.h>

#include "../buildinfo.hpp"
#include "../core/configuration.hpp"
#include "../core/log.hpp"
#include "translator.hpp"

using pt::UI::UpdateChecker;

namespace
{
    const char* LatestReleaseUrl = "https://api.github.com/repos/techniixdotcom/niix-torrent/releases/latest";

    std::array<int, 3> ParseVersion(std::string version)
    {
        if (!version.empty() && (version[0] == 'v' || version[0] == 'V')) { version.erase(0, 1); }

        std::array<int, 3> parts = { 0, 0, 0 };
        std::sscanf(version.c_str(), "%d.%d.%d", &parts[0], &parts[1], &parts[2]);
        return parts;
    }
}

UpdateChecker::UpdateChecker(wxWindow* parent, std::shared_ptr<Core::Configuration> cfg)
    : m_parent(parent),
    m_cfg(std::move(cfg))
{
    Bind(wxEVT_WEBREQUEST_STATE, &UpdateChecker::OnStateChanged, this);
}

void UpdateChecker::Check(bool manual)
{
    if (m_request.IsOk() && m_request.GetState() == wxWebRequest::State_Active) { return; }

    m_manual = manual;
    m_request = wxWebSession::GetDefault().CreateRequest(this, LatestReleaseUrl);

    if (!m_request.IsOk())
    {
        LOG(warning) << "Update checks are not supported on this system";
        return;
    }

    m_request.SetHeader("Accept", "application/vnd.github+json");
    m_request.SetHeader("User-Agent", wxString::Format("NiiXTorrent/%s", BuildInfo::version()));
    m_request.Start();
}

void UpdateChecker::OnStateChanged(wxWebRequestEvent& evt)
{
    if (evt.GetState() == wxWebRequest::State_Failed)
    {
        LOG(warning) << "Update check failed: " << evt.GetErrorDescription().utf8_string();
        return;
    }

    if (evt.GetState() != wxWebRequest::State_Completed) { return; }

    std::string version;
    std::string url;

    try
    {
        auto json = nlohmann::json::parse(evt.GetResponse().AsString().utf8_string());
        version = json.at("tag_name").get<std::string>();
        url = json.at("html_url").get<std::string>();
    }
    catch (std::exception const& ex)
    {
        LOG(warning) << "Invalid update response: " << ex.what();
        return;
    }

    if (version.size() > 1 && (version[0] == 'v' || version[0] == 'V')) { version.erase(0, 1); }

    bool newer = ParseVersion(version) > ParseVersion(BuildInfo::version());
    bool ignored = m_cfg->Get<std::string>("update_checks.ignored_version").value_or("") == version;

    if (newer && (m_manual || !ignored))
    {
        ShowUpdate(version, url);
    }
    else if (m_manual)
    {
        wxMessageBox(i18n("no_update_available"), "NiiX Torrent", wxOK | wxICON_INFORMATION, m_parent);
    }
}

void UpdateChecker::ShowUpdate(std::string const& version, std::string const& url)
{
    wxString title = wxString::Format(wxString(i18n("niixtorrent_v_available")), wxString::FromUTF8(version));

    wxRichMessageDialog dlg(m_parent, i18n("new_version_available"), title, wxYES_NO | wxICON_INFORMATION);
    dlg.SetYesNoLabels(wxString(i18n("show_on_github")), wxID_CLOSE);
    dlg.ShowCheckBox(i18n("ignore_update"));

    if (dlg.ShowModal() == wxID_YES)
    {
        wxLaunchDefaultBrowser(wxString::FromUTF8(url));
    }

    if (dlg.IsCheckBoxChecked())
    {
        m_cfg->Set("update_checks.ignored_version", version);
    }
}
