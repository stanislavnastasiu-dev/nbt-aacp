// Host test of map_freeze.hpp: BMW's main map and the split screen's are frozen while our page covers them (#408), and
// never while one of them is on screen (status 1).
//   g++ -Wall -Wextra -Isrc/android_auto/knob src/android_auto/knob/test_map_freeze_host.cpp -o /tmp/tmf && /tmp/tmf
#include "map_freeze.hpp"
#include <stdio.h>

using namespace mapfreeze;

static int g_fail = 0, g_n = 0;
static void check(const char* what, bool ok) { ++g_n; if (!ok) { ++g_fail; printf("FAIL %s\n", what); } }

// the main loop from `from` to before `to`, a pass every 20 ms: how often `want` came, *first: when for the first time (-1)
static int run(Map& m, bool front, long long from, long long to, Action want, long long* first = 0) {
    int n = 0;
    if (first) *first = -1;
    for (long long t = from; t < to; t += 20) {
        m.takeAsk(true, t);
        if (m.step(true, front, t) != want) continue;
        if (!n++ && first) *first = t;
    }
    return n;
}
// a map that is known, its page's other side on screen until 10000, frozen by our page after it
static Map frozen() {
    Map m;
    m.address(0x2027);
    run(m, false, 0, 10000, kFreeze);
    m.status(0);
    run(m, true, 10000, 12000, kFreeze);
    m.status(2);
    return m;
}

int main() {
    long long t;
    {
        Map m;
        check("no address: nothing", run(m, true, 0, 30000, kFreeze) == 0);
        m.address(0x2027);
        check("the registration once", m.takeAsk(true, 0) && !m.takeAsk(true, 20));
        check("again after the link was down", !m.takeAsk(false, 40) && m.takeAsk(true, 60));
        m.address(0x2027);
        check("not again for the same address", !m.takeAsk(true, 80));
        m.address(0x2030);
        check("again for another address", m.takeAsk(true, 100));
        check("link down: nothing", m.step(false, true, 60000) == kNothing);
    }
    {
        Map m;
        m.address(0x2027);
        check("our page not on screen: nothing", run(m, false, 0, 10000, kFreeze) == 0);
        check("no status yet: one 2, 1 s after our page", run(m, true, 10000, 15000, kFreeze, &t) == 1 && t >= 10900 && t <= 11100);
        check("again every 10 s until the status says 2", run(m, true, 15000, 45000, kFreeze) == 3);
        m.status(2);
        check("then no more", run(m, true, 45000, 200000, kFreeze) == 0);
    }
    {
        Map m = frozen();
        m.status(0);
        check("iDrive's 0 long after: 2 at once", run(m, true, 40000, 45000, kFreeze, &t) == 1 && t == 40000);
        m.status(2);
        m.status(0);
        check("iDrive's 0 soon after: 10 s after the last 2", run(m, true, 45000, 55000, kFreeze, &t) == 1 && t == 50000);
    }
    {   // the split screen opened right after our page, a few times
        Map m = frozen();
        for (int i = 0; i < 3; ++i) {
            const long long at = 40000 + i * 20000;
            m.status(1);
            check("on screen: no 2, our page hidden", run(m, false, at, at + 5000, kFreeze) == 0);
            check("on screen: no 2, our page in front", run(m, true, at + 5000, at + 10000, kFreeze) == 0);
            m.status(0);
            check("closed: 2 again", run(m, true, at + 10000, at + 15000, kFreeze) == 1);
            m.status(2);
        }
    }
    {   // iDrive's 1 and our 2 cross
        Map m = frozen();
        m.status(1);
        m.status(2);
        check("2 after iDrive's 1: woken once", run(m, false, 40000, 45000, kWake, &t) == 1 && t == 40000);
        m.status(1);
        check("then left alone", run(m, true, 45000, 90000, kFreeze) == 0 && run(m, true, 90000, 95000, kWake) == 0);
    }
    {
        Map m = frozen();
        check("our page away: nothing", run(m, false, 40000, 50000, kFreeze) == 0);
        check("our page back at 2: one 2 all the same", run(m, true, 50000, 90000, kFreeze) == 1);
    }
    {   // each map for itself
        Map a = frozen(), b = frozen();
        b.status(1);
        a.status(0);
        check("01 frozen while 02 is on screen", run(a, true, 40000, 45000, kFreeze) == 1 && run(b, true, 40000, 45000, kFreeze) == 0);
    }
    printf("%d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
