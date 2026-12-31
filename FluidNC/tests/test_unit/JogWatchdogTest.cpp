#include <gtest/gtest.h>
#include "../src/JogWatchdog.h"

static constexpr uint32_t TO = 1000;

TEST(JogWatchdog, RecognizesJogLines) {
    EXPECT_TRUE(JogWatchdog::isJogLine("$J=G91 G21 X10 F1000"));
    EXPECT_TRUE(JogWatchdog::isJogLine(" $j=G91X1F100"));
    EXPECT_TRUE(JogWatchdog::isJogLine("$Jog=G91X1F100"));
    EXPECT_FALSE(JogWatchdog::isJogLine("$H"));
    EXPECT_FALSE(JogWatchdog::isJogLine("$"));
    EXPECT_FALSE(JogWatchdog::isJogLine("$J"));
    EXPECT_FALSE(JogWatchdog::isJogLine(""));
    EXPECT_FALSE(JogWatchdog::isJogLine("G1 X10"));
}

TEST(JogWatchdog, SilentDeviceCancelsItsJogAndRepeats) {
    JogWatchdog w;
    w.alive(5000);
    w.jogRequested(5000);
    EXPECT_FALSE(w.mustCancel(6000, TO, true, false));
    EXPECT_TRUE(w.mustCancel(6001, TO, true, false));
    EXPECT_TRUE(w.firstCancel());
    EXPECT_FALSE(w.mustCancel(6020, TO, true, false));
    EXPECT_TRUE(w.mustCancel(6051, TO, true, false));
    EXPECT_FALSE(w.firstCancel());
}

TEST(JogWatchdog, PollingDeviceKeepsALongJog) {
    JogWatchdog w;
    w.jogRequested(0);
    for (uint32_t t = 0; t < 60000; t += 10) {
        if (t % 200 == 0) {
            w.alive(t);
        }
        ASSERT_FALSE(w.mustCancel(t, TO, true, false));
    }
}

TEST(JogWatchdog, IgnoresJogsOfOthers) {
    JogWatchdog w;
    w.alive(0);
    EXPECT_FALSE(w.mustCancel(5000, TO, true, false));
    // Own jog finished, later another channel jogs while this one is silent
    w.jogRequested(5000);
    w.alive(5000);
    EXPECT_FALSE(w.mustCancel(5100, TO, true, false));
    EXPECT_FALSE(w.mustCancel(5700, TO, false, false));
    EXPECT_FALSE(w.mustCancel(9000, TO, true, false));
}

TEST(JogWatchdog, NeverActsOutsideJogState) {
    JogWatchdog w;
    w.alive(0);
    w.jogRequested(0);
    EXPECT_FALSE(w.mustCancel(4000, TO, false, true));
}

TEST(JogWatchdog, BufferedJogStartingDuringSilenceIsCancelled) {
    JogWatchdog w;
    w.alive(0);
    w.jogRequested(0);
    EXPECT_TRUE(w.mustCancel(1100, TO, true, true));
    EXPECT_FALSE(w.mustCancel(1200, TO, false, true));
    EXPECT_TRUE(w.mustCancel(1300, TO, true, false));
}

TEST(JogWatchdog, DisabledByZero) {
    JogWatchdog w;
    w.jogRequested(0);
    EXPECT_FALSE(w.mustCancel(100000, 0, true, false));
}

TEST(JogWatchdog, SurvivesMillisWrap) {
    JogWatchdog w;
    w.alive(0xFFFFFF00u);
    w.jogRequested(0xFFFFFF00u);
    EXPECT_FALSE(w.mustCancel(0x00000100u, TO, true, false));
    EXPECT_TRUE(w.mustCancel(0x00000400u, TO, true, false));
}
