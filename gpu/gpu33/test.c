// SPDX-License-Identifier: GPL-2.0+
#include "../gpu32/fixture.h"
#define readl fixture_read
#include "snapshot.h"
int main(void)
{
    for (mode=0;mode<4;mode++) {
        reads=clock_ms=0;
        gpu33_snapshot();
        if (mode<2) {
            assert(clock_ms==60000 && strstr(screen[1],"301   last valid at 30000 ms"));
            assert(strstr(screen[9],"Watch complete"));
            assert(strstr(screen[3],"Initial TX 0 RX 4   Final TX 0 RX 4"));
            if (!mode) {
                assert(strstr(screen[2],"Table 13 CID 4 flags 20f refs 1"));
                assert(strstr(screen[4],"TX 01 RX 10   changes 0"));
                assert(strstr(screen[5],"No state transition observed"));
                assert(strstr(screen[6],"TX head/tail 288/288 to 288/288"));
                assert(strstr(screen[7],"RX head/tail 120/120 to 120/120"));
                assert(strstr(screen[8],"changes 0   nonempty samples 0"));
            } else {
                assert(strstr(screen[4],"TX 01 RX 11   changes 2"));
                assert(strstr(screen[5],"500 ms   last 30000 ms"));
                assert(strstr(screen[8],"changes 2   nonempty samples 1"));
            }
        } else if (mode==2) {
            assert(clock_ms==30300 && strstr(screen[9],"metadata changed"));
            assert(strstr(screen[1],"samples 3 "));
        } else {
            assert(clock_ms==30000 && strstr(screen[9],"Unsupported heap"));
            assert(!strstr(screen[4],"TX"));
        }
    }
    puts("GPU33 handset replay, transient activity, metadata change and invalid heap passed");
}
