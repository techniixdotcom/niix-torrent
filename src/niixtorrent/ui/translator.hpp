#pragma once

#include <map>
#include <string>
#include <vector>

#define i18n(key) pt::UI::Translator::GetInstance().Translate(key)

namespace pt::UI
{
    class Translator
    {
    public:
        struct Language
        {
            std::string locale;
            std::wstring name;
        };

        static Translator& GetInstance();

        Translator(Translator const&) = delete;
        void operator=(Translator const&) = delete;

        std::string GetLocale() const;
        std::vector<Language> Languages() const;
        void SetLocale(std::string const& locale);
        std::wstring Translate(std::string const& key) const;

    private:
        using Strings = std::map<std::string, std::wstring>;

        Translator() = default;

        static Strings Load(std::string const& locale);

        std::string m_locale = "en-US";
        Strings m_strings;
        Strings m_fallback;
    };
}
