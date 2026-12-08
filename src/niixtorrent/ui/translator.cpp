#include "translator.hpp"

#include <algorithm>
#include <cstring>

#include <nlohmann/json.hpp>
#include <wx/intl.h>
#include <wx/uilocale.h>

#ifdef _WIN32
#include <Windows.h>
#endif

#include "../core/embeddedresources.hpp"
#include "../core/log.hpp"
#include "../core/utils.hpp"

using pt::UI::Translator;

namespace
{
    const char* FallbackLocale = "en-US";

    pt::Core::EmbeddedResource const* Find(std::string const& locale)
    {
        for (auto res = pt::Core::EmbeddedLanguages(); res->name != nullptr; ++res)
        {
            if (locale == res->name) { return res; }
        }
        return nullptr;
    }

    std::wstring DisplayName(std::string const& locale)
    {
        wxString tag = wxString::FromUTF8(locale);
        wxString name;

#ifdef _WIN32
        wchar_t buffer[256] = { 0 };
        if (GetLocaleInfoEx(tag.wc_str(), LOCALE_SLOCALIZEDLANGUAGENAME, buffer, 256) > 0)
        {
            name = buffer;
        }
#endif

        if (name.empty())
        {
            if (const wxLanguageInfo* info = wxUILocale::FindLanguageInfo(wxLocaleIdent::FromTag(tag)))
            {
                name = info->DescriptionNative.empty() ? info->Description : info->DescriptionNative;
            }
        }

        return (name.empty() ? tag : name).ToStdWstring();
    }
}

Translator& Translator::GetInstance()
{
    static Translator translator;
    return translator;
}

std::string Translator::GetLocale() const
{
    return m_locale;
}

std::vector<Translator::Language> Translator::Languages() const
{
    std::vector<Language> result;

    for (auto res = Core::EmbeddedLanguages(); res->name != nullptr; ++res)
    {
        result.push_back({ res->name, DisplayName(res->name) });
    }

    std::sort(result.begin(), result.end(), [](Language const& lhs, Language const& rhs) { return lhs.name < rhs.name; });

    return result;
}

Translator::Strings Translator::Load(std::string const& locale)
{
    Strings strings;
    auto res = Find(locale);

    if (res == nullptr) { return strings; }

    try
    {
        auto json = nlohmann::json::parse(res->data, res->data + res->size);

        for (auto const& [key, value] : json.items())
        {
            strings.emplace(key, Utils::toStdWString(value.get<std::string>()));
        }
    }
    catch (std::exception const& ex)
    {
        LOG(error) << "Failed to load translations for " << locale << ": " << ex.what();
    }

    return strings;
}

void Translator::SetLocale(std::string const& locale)
{
    std::string selected = FallbackLocale;

    if (Find(locale) != nullptr)
    {
        selected = locale;
    }
    else
    {
        std::string language = locale.substr(0, locale.find('-'));

        if (Find(language) != nullptr)
        {
            selected = language;
        }
        else
        {
            for (auto res = Core::EmbeddedLanguages(); res->name != nullptr; ++res)
            {
                if (std::strncmp(res->name, language.c_str(), language.size()) == 0)
                {
                    selected = res->name;
                    break;
                }
            }
        }

        LOG(info) << "Adjusting locale from " << locale << " to " << selected << " in order to match available language";
    }

    m_locale = selected;
    m_strings = Load(selected);
    m_fallback = selected == FallbackLocale ? Strings() : Load(FallbackLocale);
}

std::wstring Translator::Translate(std::string const& key) const
{
    if (auto it = m_strings.find(key); it != m_strings.end()) { return it->second; }
    if (auto it = m_fallback.find(key); it != m_fallback.end()) { return it->second; }
    return Utils::toStdWString(key);
}
