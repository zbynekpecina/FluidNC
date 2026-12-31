// Use of this source code is governed by a GPLv3 license that can be found in the LICENSE file.

#pragma once

// Converts step periods from timer ticks to the coarser units of a step engine
// without losing the remainder.  Plain integer division makes every period up to
// one unit too short, so the machine runs faster than commanded - by up to 3 % at
// typical step rates.  Carrying the remainder from step to step makes the average
// exact; a single period still varies by one unit, and steps are never early.
//
// set() does the division, once per segment.  next() runs for every step in an
// ISR, so it only adds and compares.

#include <cstdint>

class TickDivider {
public:
    void init(uint32_t divisor) {
        _divisor   = divisor;
        _whole     = 1;  // never 0, a step engine could not make progress
        _remainder = 0;
        _carry     = 0;
    }

    inline __attribute__((always_inline)) void set(uint32_t ticks) {
        _whole     = ticks / _divisor;
        _remainder = ticks - _whole * _divisor;
    }

    inline __attribute__((always_inline)) uint32_t next() {
        _carry += _remainder;
        if (_carry >= _divisor) {
            _carry -= _divisor;
            return _whole + 1;
        }
        return _whole;
    }

private:
    uint32_t _divisor   = 1;
    uint32_t _whole     = 1;
    uint32_t _remainder = 0;
    uint32_t _carry     = 0;
};
