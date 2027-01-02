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
    // The driver is armed only by the explicit fresh-directory test command.
    inline static unsigned evac_poll_ = 0;
    inline static clock::time_point evac_origin_{};
    inline static double evac_first_ms_ = 0;
    clock::time_point start_{};
    clock::time_point last_{};
    inline static clock::time_point first_input_origin_{};
    inline static bool first_input_armed_ = false;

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
        struct evac_test_finished {};
        static void reset_first_input() { first_input_armed_ = false; }
        static bool evac_probe_armed() { return evac_poll_ == 1; }
        static void begin_evac_probe() {
            evac_origin_ = clock::now();
            evac_poll_ = 1;
        }
        static double evac_first_input_ms() { return evac_first_ms_; }
        static bool submit_evac_pause() {
            if( evac_poll_ == 1 ) {
                evac_first_ms_ = std::chrono::duration<double, std::milli>( clock::now() - evac_origin_ ).count();
                evac_poll_ = 2;
                return true;
            }
            if( evac_poll_ == 2 ) {
                evac_poll_ = 0;
                throw evac_test_finished{};
            }
            return false;
        }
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
        // Only a successful normal start_game arms this one-shot observation.
        void expect_first_input() const {
            if( enabled_ ) {
                first_input_origin_ = start_;
                first_input_armed_ = true;
            }
        }
        static void note_first_input() {
            if( first_input_armed_ ) {
                first_input_armed_ = false;
                const auto ms = std::chrono::duration<double, std::milli>(
                                    clock::now() - first_input_origin_ ).count();
                std::fprintf( stderr, "[breeze-perf] new_game | first_input_poll | %.3f ms\n", ms );
                std::fflush( stderr );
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
