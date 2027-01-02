#pragma once
#ifndef CATA_SRC_BREEZE_PERF_HELPERS_H
#define CATA_SRC_BREEZE_PERF_HELPERS_H

#include <algorithm>
#include <cstddef>
#include <vector>

// Local to one overmap query. Never retain a verdict across content reloads
// or between different match modes, world generation passes, or target names.
class breeze_terrain_match_cache
{
    std::vector<signed char> values_;
    public:
        explicit breeze_terrain_match_cache( std::size_t size ) : values_( size, -1 ) {}
        template<typename F>
        bool get( int index, const F &compute ) {
            const auto id = static_cast<std::size_t>( index );
            if( id >= values_.size() ) {
                return compute();
            }
            auto &value = values_[id];
            if( value < 0 ) {
                value = compute() ? 1 : 0;
            }
            return value != 0;
        }
};

// A repeated one-hop substitution may change the result only when applying
// the map to a replacement value can change that value again.
template<typename Map>
bool breeze_requires_legacy_walk( const Map &replacements )
{
    return std::any_of( replacements.begin(), replacements.end(), [&replacements]( const auto &entry ) {
        const auto next = replacements.find( entry.second );
        return next != replacements.end() && next->second != entry.second;
    } );
}

#endif // CATA_SRC_BREEZE_PERF_HELPERS_H
