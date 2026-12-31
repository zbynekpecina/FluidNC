// Use of this source code is governed by a GPLv3 license that can be found in the LICENSE file.

#pragma once

// Decides when a jog must be cancelled because the device that started it has
// gone silent, e.g. a pendant whose cable was pulled out.  Pure logic, without
// hardware or OS dependencies, so it can be unit tested.
//
// It only ever acts on a jog, and only on one requested by the channel that
// owns this object.  Programs, homing and jogs from other channels are left alone.

#include <cstdint>
#include <cctype>

class JogWatchdog {
public:
    // A jog starts shortly after its line is accepted and jogs sent in pieces
    // can touch Idle between them, so stay armed across short gaps.
    static constexpr uint32_t settle_ms = 500;
    // While the silence lasts, repeat the cancel: jog lines that were already
    // buffered can start another movement.
    static constexpr uint32_t repeat_ms = 50;

    // True for "$J=..." and its long form "$Jog=..."
    static bool isJogLine(const char* line) {
        while (*line == ' ' || *line == '\t') {
            ++line;
        }
        if (*line++ != '$' || std::toupper(static_cast<unsigned char>(*line++)) != 'J') {
            return false;
        }
        if (std::toupper(static_cast<unsigned char>(line[0])) == 'O' && std::toupper(static_cast<unsigned char>(line[1])) == 'G') {
            line += 2;
        }
        return *line == '=';
    }

    void alive(uint32_t now) { _last_alive = now; }

    void jogRequested(uint32_t now) {
        _armed    = true;
        _last_use = now;
    }

    // Call regularly, after all received input has been processed.
    // jogging: the machine is in the Jog state.
    // pending: a line from this channel has not been executed yet.
    bool mustCancel(uint32_t now, uint32_t timeout_ms, bool jogging, bool pending) {
        if (!_armed || !timeout_ms) {
            return false;
        }
        if (jogging || pending) {
            _last_use = now;
        } else if (now - _last_use > settle_ms) {
            _armed      = false;
            _cancelling = false;
            return false;
        }
        if (now - _last_alive <= timeout_ms) {
            _cancelling = false;
            return false;
        }
        if (!jogging || (_cancelling && now - _last_cancel < repeat_ms)) {
            return false;
        }
        _first       = !_cancelling;
        _cancelling  = true;
        _last_cancel = now;
        return true;
    }

    // Whether the last cancel was the first one of this silence, for logging once.
    bool firstCancel() const { return _first; }

private:
    uint32_t _last_alive  = 0;
    uint32_t _last_use    = 0;
    uint32_t _last_cancel = 0;
    bool     _armed       = false;
    bool     _cancelling  = false;
    bool     _first       = false;
};
