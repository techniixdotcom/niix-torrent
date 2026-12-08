#pragma once

#include <string>

#include <libtorrent/add_torrent_params.hpp>
#include <libtorrent/announce_entry.hpp>
#include <libtorrent/magnet_uri.hpp>
#include <libtorrent/torrent_handle.hpp>
#include <libtorrent/torrent_status.hpp>

namespace pt::BitTorrent
{
    inline std::string MakeMagnetUri(libtorrent::torrent_handle const& handle)
    {
        if (!handle.is_valid()) { return std::string(); }

        libtorrent::add_torrent_params params;
        params.info_hashes = handle.info_hashes();
        params.name = handle.status(libtorrent::torrent_handle::query_name).name;

        for (auto const& tracker : handle.trackers())
        {
            params.trackers.push_back(tracker.url);
            params.tracker_tiers.push_back(tracker.tier);
        }

        for (auto const& seed : handle.url_seeds())
        {
            params.url_seeds.push_back(seed);
        }

        return libtorrent::make_magnet_uri(params);
    }
}
