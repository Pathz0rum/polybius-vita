#if !defined(VITA) || defined(REPLAY)
#include "replay.h"
#endif
#ifdef VITA
#include "vita.h"
#else
#ifdef CAPTURE
#include "capture.h"
#endif
// Never opens a window. Run in a scratch directory containing just the import.
int main(int argc, char **argv) {
    if (!load()) {
        printf("load %d\n", nf);
        return 1;
    }
    #ifdef CAPTURE
    if(!prepareWires())return 1;
#endif
    int mode = argc > 1 ? atoi(argv[1]) : 0;
    int samples = 0, peak = 0, stage = 0, damage = 0, scored = 0;
    for (int i = 0; i < (mode ? 6000 : 3000); i++) {
        memset(key, 0, sizeof key);
        if (mode == 6) {
            if (playlevel(i))
                return 0;
        } else if (mode == 5) {
            if (i == 45)
                key[6] = 1;
            key[57] = i >= 60;
            if (i == 300 && pc == 2944) {
                I(52) = 3012;
                I(74) = 0;
                I(67) = 1;
            }
            if (i > 300 && arrays[17001].s && I(74) < 0 && I(138) > 203100 &&
                atoi(arrays[17001].s[23]) == I(138) && arrays[17001].s[12][0] == 97) {
                FILE *f = fopen("polybiusscores.dat", "rb");
                if (!f)
                    return 1;
                fclose(f);
                arrays[17001].s[23][0] = 0;
                transfer(17001, "arrays/polybiusscores.dat", 0);
                printf("reloaded %s %s expected %d\n", arrays[17001].s[12], arrays[17001].s[23], I(138));
                return atoi(arrays[17001].s[23]) != I(138);
            }
        } else if (mode == 1) {
            if (i == 45)
                key[11] = 1;
            if (pc == 33234)
                key[I(171) == 15 ? 57 : 31] = 1;
            if (pc == 36900) {
                int k = I(171), goal[] = {0, 35, 34, 31, 54, 12, 24, 45, 43};
                key[I(182) < goal[k] ? 17 : k == 8 ? 57 : 32] = 1;
            }
        } else if (mode == 2) {
            if (i == 45)
                key[10] = 1;
            if (i == 200)
                key[10] = 1;
        } else if (mode != 3) {
            key[6] = i == 45;
            key[57] = i >= 60 && i % 3 != 0;
            key[30] = i % 160 < 100;
            if (mode == 4 && pc == 2944 && i > 300 && stage < 20) {
                // Exercise background dispatch and transitions without claiming a normal clear.
                if (i % 50 == 1) {
                    I(69) = stage++;
                    I(128) = 0;
                    I(78) = 1;
                }
            }
        }
        if (!step())
            return 1;
        if (pc == 2944) {
            scored |= I(52) > 0;
            damage |= I(29) < 100;
        }
#ifdef CAPTURE
        if (i == 3 || i == 50 || i == 151 || i == 310 || i == 750 || i == 1000 || pc == 14546 && i % 5 == 0)
            capture(i);
#endif
        short tmp[1024];
        samples += 48000 / rate;
        while (samples > 0) {
            int n = samples > 512 ? 512 : samples;
            mix(tmp, n);
            for (int j = 0; j < 2 * n; j++)
                if (abs(tmp[j]) > peak)
                    peak = abs(tmp[j]);
            samples -= n;
        }
        if ((i + 1) % 500 == 0 || i == 49 || i == 99 || i == 299)
            printf(
                "tick %d pc %d credit %d lives %d score %d base %d age %d shield %d menu %d code %d\n",
                i + 1, pc, I(56), I(74), I(52), I(75), I(78), I(29), I(171), I(32));
        if (mode == 1 && pc > 37192 && pc < 43078 && I(32)) {
            printf("Higher functions reached at %d\n", pc);
            return 0;
        }
    }
    printf("mode %d audio peak %d scored %d damage %d backgrounds injected %d\n", mode, peak, scored,
           damage, stage);
    return mode == 6 || mode == 1 || mode == 5 || (!mode && (!peak || !damage || !scored)) ||
           (mode == 4 && stage != 20);
}
#endif
