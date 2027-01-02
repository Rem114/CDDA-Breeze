#pragma once
#ifndef CATA_SRC_BREEZE_PHASE2_H
#define CATA_SRC_BREEZE_PHASE2_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <type_traits>
#include <unordered_set>

namespace breeze_phase2
{
// Diagnostic switches are read once per process. Unknown values fail safe to
// stage-one algorithms. No cache introduced here survives a palette or a recipe.
struct settings {
    bool map;
    bool recipe;
    bool audit;
};
inline const settings &mode()
{
    static const settings config = [] {
        const char *s = std::getenv( "BREEZE_DEV_LOAD_PATH" );
        const bool both = !s || std::strcmp( s, "both" ) == 0;
        const char *audit = std::getenv( "BREEZE_DEV_LOAD_AUDIT" );
        return settings{ both || ( s && std::strcmp( s, "map" ) == 0 ),
                         both || ( s && std::strcmp( s, "recipe" ) == 0 ),
                         audit && std::strcmp( audit, "1" ) == 0 };
    }();
    return config;
}
struct verification_counts {
    unsigned long long rows = 0;
    unsigned long long cells = 0;
    unsigned long long simple = 0;
    unsigned long long categories = 0;
};
inline verification_counts &counts()
{
    static thread_local verification_counts c;
    return c;
}
inline bool printable_ascii_row( const std::string &s )
{
    // Empty, controls, combining marks and wide glyphs keep the old width rules.
    return !s.empty() && std::all_of( s.begin(), s.end(), []( unsigned char c ) {
        return c >= 32 && c <= 126;
    } );
}
template<typename Entry> class ascii_lookup
{
    std::array<std::optional<Entry>, 95> slots_;
    public:
        template<typename F>
        const Entry &get( unsigned char c, const F &resolve ) {
            // Called only for bytes in a nonempty printable-ASCII row.
            auto &slot = slots_[c - 32];
            if( !slot ) {
                slot.emplace( resolve( static_cast<char>( c ) ) );
            }
            return *slot;
        }
};
template<typename Groups>
bool simple_components( const Groups &groups )
{
    if( groups.empty() ) {
        return true;
    }
    if( groups.size() == 1 ) {
        return !groups.front().empty();
    }
    using id_type = std::decay_t<decltype( groups.front().front().type )>;
    std::unordered_set<id_type> seen;
    for( const auto &group : groups ) {
        if( group.empty() ) {
            return false;
        }
        for( const auto &item : group ) {
            if( !seen.insert( item.type ).second ) {
                // Conservative: duplicates even within one OR-list use the old path.
                return false;
            }
        }
    }
    return true;
}
} // namespace breeze_phase2

#endif
