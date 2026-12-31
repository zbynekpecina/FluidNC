#include <gtest/gtest.h>
#include "../../include/Driver/TickDivider.h"

TEST(TickDivider, AverageIsExactAndStepsAreNeverEarly) {
    for (uint32_t divisor : { 40u, 80u }) {
        for (uint32_t ticks = 400; ticks < 20000; ticks += 37) {
            TickDivider d;
            d.init(divisor);
            d.set(ticks);
            uint64_t sum = 0;
            for (uint32_t n = 1; n <= 200; ++n) {
                uint32_t units = d.next();
                ASSERT_TRUE(units == ticks / divisor || units == ticks / divisor + 1);
                sum += units;
                // Behind the ideal time by less than one unit, never ahead by one
                ASSERT_LE(sum * divisor, uint64_t(ticks) * n);
                ASSERT_GT(sum * divisor + divisor, uint64_t(ticks) * n);
            }
        }
    }
}

TEST(TickDivider, ExactMultipleIsUnchanged) {
    TickDivider d;
    d.init(80);
    d.set(8000);
    for (int i = 0; i < 100; ++i) {
        EXPECT_EQ(d.next(), 100u);
    }
}

TEST(TickDivider, CarrySurvivesAPeriodChange) {
    TickDivider d;
    d.init(80);
    uint64_t ideal = 0, sum = 0;
    for (uint32_t ticks = 5001; ticks < 9001; ticks += 13) {
        d.set(ticks);
        for (int i = 0; i < 5; ++i) {
            ideal += ticks;
            sum += d.next();
        }
    }
    EXPECT_LE(sum * 80, ideal);
    EXPECT_GT(sum * 80 + 80, ideal);
}
