#pragma once

#include <functional>
#include <memory>
#include <string>

namespace pt::BitTorrent
{
    class TorrentHandle;
    struct TorrentStatus;
}

namespace pt::UI::Filters
{
    class TorrentFilter
    {
    public:
        using Predicate = std::function<bool(BitTorrent::TorrentStatus const&)>;

        static std::unique_ptr<TorrentFilter> Parse(std::string const& query, std::string& error);

        bool Includes(BitTorrent::TorrentHandle const& torrent) const;

    private:
        explicit TorrentFilter(Predicate predicate);

        Predicate m_predicate;
    };
}
