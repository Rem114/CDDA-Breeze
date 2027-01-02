#pragma once
#ifndef CATA_SRC_BREEZE_LOAD_TIMER_H
#define CATA_SRC_BREEZE_LOAD_TIMER_H

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Dev measurement only. Off unless explicitly enabled at process startup. No
// save data, player names, or paths are logged. Nested totals are not additive.
class breeze_load_timer
{
    using clock = std::chrono::steady_clock;
    const char *phase_;
    bool enabled_;
    clock::time_point start_{};
    clock::time_point last_{};

    static bool requested() {
        static const bool enabled = [] {
            const char *v = std::getenv( "BREEZE_LOAD_PROFILE" );
            return v && std::strcmp( v, "1" ) == 0;
        }();
        return enabled;
    }

    void record( const char *part, clock::duration delta ) const {
        std::fprintf( stderr, "[breeze-perf] %s | %s | %.3f ms\n", phase_, part,
                      std::chrono::duration<double, std::milli>( delta ).count() );
    }

    public:
        explicit breeze_load_timer( const char *phase ) : phase_( phase ), enabled_( requested() ) {
            if( enabled_ ) {
                start_ = last_ = clock::now();
            }
        }
        breeze_load_timer( const breeze_load_timer & ) = delete;
        breeze_load_timer &operator=( const breeze_load_timer & ) = delete;
        ~breeze_load_timer() {
            if( enabled_ ) {
                record( "TOTAL", clock::now() - start_ );
            }
        }
        void mark( const char *part ) {
            if( enabled_ ) {
                const auto now = clock::now();
                record( part, now - last_ );
                last_ = clock::now();
            }
        }
};

#endif // CATA_SRC_BREEZE_LOAD_TIMER_H
