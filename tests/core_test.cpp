// Tests for the VoxAP DSP core. Build with -DVOXAP_TESTS_ONLY=ON (no JUCE needed).
#include "VoxAPDSP.h"

#include <cstdio>
#include <cstdlib>
#include <random>

using namespace voxap;

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf("  FAIL: " __VA_ARGS__); std::printf("\n"); } } while (0)

constexpr double fs = 48000.0;

struct Sig {
    std::vector<float> l, r;
    explicit Sig(int n) : l((size_t)n), r((size_t)n) {}
    float* p[2];
    float* const* ptrs() { p[0] = l.data(); p[1] = r.data(); return p; }
};

// Run `seconds` of a 1 kHz sine at `amp` through the rider, block by block.
static void runTone(Rider& rd, double seconds, float amp, double* phase,
                    const float* scAmp = nullptr) {
    const int block = 256;
    int total = (int)(seconds * fs);
    Sig s(block), sc(block);
    while (total > 0) {
        const int n = std::min(block, total);
        for (int i = 0; i < n; ++i) {
            const float v = amp * (float)std::sin(*phase);
            *phase += 2.0 * kPi * 1000.0 / fs;
            s.l[(size_t)i] = s.r[(size_t)i] = v;
            if (scAmp) sc.l[(size_t)i] = sc.r[(size_t)i] = *scAmp * (float)std::sin(*phase * 0.37);
        }
        if (scAmp) {
            float* scp[2] = { sc.l.data(), sc.r.data() };
            const float* const* cs = scp;
            rd.process(s.ptrs(), 2, n, cs, 2);
        } else {
            rd.process(s.ptrs(), 2, n);
        }
        total -= n;
    }
}

static Rider make(Settings st) {
    Rider rd;
    rd.prepare(fs, 2);
    rd.setSettings(st);
    return rd;
}

static float ampForDb(float db) { return dbToGain(db) * std::sqrt(2.0f); } // sine RMS -> peak

int main() {
    std::printf("VoxAP core tests\n");

    // 1. Converges to target inside range.
    {
        Settings st; st.rangeLowDb = -24; st.rangeHighDb = 24; st.speed = 20;
        Rider rd = make(st); double ph = 0;
        runTone(rd, 3.0, ampForDb(-27), &ph);
        const float expect = st.targetDb - rd.getLevelDb();
        std::printf("[1] level %.2f dB, ride %.2f dB (expect %.2f)\n", rd.getLevelDb(), rd.getRideDb(), expect);
        CHECK(std::fabs(rd.getRideDb() - expect) < 0.3f, "ride did not converge to target");
        CHECK(std::fabs(rd.getOutputLevelDb() - st.targetDb) < 0.3f, "output level not at target");
    }

    // 2. Range limits boost and cut.
    {
        Settings st; st.rangeLowDb = -6; st.rangeHighDb = 4; st.speed = 10;
        Rider rd = make(st); double ph = 0;
        runTone(rd, 2.0, ampForDb(-32), &ph);
        std::printf("[2] quiet: ride %.2f (max +4)\n", rd.getRideDb());
        CHECK(std::fabs(rd.getRideDb() - 4.0f) < 0.05f, "boost not clamped at range high");
        runTone(rd, 2.0, ampForDb(-3), &ph);
        std::printf("    loud:  ride %.2f (min -6)\n", rd.getRideDb());
        CHECK(std::fabs(rd.getRideDb() + 6.0f) < 0.05f, "cut not clamped at range low");
    }

    // 3. Gate holds the fader through silence instead of boosting noise.
    {
        Settings st; st.rangeLowDb = -12; st.rangeHighDb = 12; st.speed = 10;
        Rider rd = make(st); double ph = 0;
        runTone(rd, 2.0, ampForDb(-24), &ph);
        const float before = rd.getRideDb();
        runTone(rd, 3.0, 0.0f, &ph);
        std::printf("[3] ride before silence %.2f, after 3 s silence %.2f, gate %d\n",
                    before, rd.getRideDb(), (int)rd.isGateOpen());
        CHECK(!rd.isGateOpen(), "gate should be closed in silence");
        CHECK(std::fabs(rd.getRideDb() - before) < 0.5f, "fader moved during silence");
    }

    // 4. Low vocal sensitivity ignores quiet material (bleed / room noise).
    {
        Settings st; st.vocalSens = 0; st.speed = 10;          // gate at target-6 = -24
        Rider rd = make(st); double ph = 0;
        runTone(rd, 2.0, ampForDb(-36), &ph);
        std::printf("[4] sens 0, -36 dB input: ride %.2f, gate %d\n", rd.getRideDb(), (int)rd.isGateOpen());
        CHECK(!rd.isGateOpen() && std::fabs(rd.getRideDb()) < 0.01f, "low sensitivity should ignore quiet input");
        st.vocalSens = 100;                                     // gate at target-42 = -60
        rd.setSettings(st);
        runTone(rd, 2.0, ampForDb(-36), &ph);
        std::printf("    sens 100: ride %.2f, gate %d\n", rd.getRideDb(), (int)rd.isGateOpen());
        CHECK(rd.isGateOpen() && rd.getRideDb() > 8.5f, "high sensitivity should ride quiet input");
    }

    // 5. Speed sets how fast the fader moves.
    {
        auto timeTo63 = [](float speed) {
            Settings st; st.speed = speed; st.rangeHighDb = 12;
            Rider rd = make(st); double ph = 0;
            // settle on target first, then drop the input by 6 dB
            runTone(rd, speed > 50 ? 12.0 : 2.0, ampForDb(-18.8f), &ph);
            const float start = rd.getRideDb();
            float t = 0;
            while (t < 10.0f) {
                runTone(rd, 0.005, ampForDb(-24.8f), &ph);
                t += 0.005f;
                if (rd.getRideDb() - start >= 0.632f * 6.0f) break;
            }
            return t;
        };
        const float fast = timeTo63(0), mid = timeTo63(50), slow = timeTo63(100);
        std::printf("[5] 63%% of a 6 dB move: fast %.3f s, mid %.3f s, slow %.3f s\n", fast, mid, slow);
        CHECK(fast < 0.15f, "fast speed too slow");
        CHECK(mid > 0.15f && mid < 0.40f, "mid speed out of range");
        CHECK(slow > 1.2f && slow < 2.0f, "slow speed out of range");
    }

    // 6. Lookahead delays audio by exactly 10 ms and reports it.
    {
        Settings st; st.lookahead = true;
        Rider rd = make(st);
        CHECK(rd.latencySamples() == 480, "latency should be 480 samples at 48 kHz");
        Sig s(2048); s.l[0] = s.r[0] = 1.0f;
        rd.process(s.ptrs(), 2, 2048);
        int peak = 0; for (int i = 1; i < 2048; ++i) if (std::fabs(s.l[(size_t)i]) > std::fabs(s.l[(size_t)peak])) peak = i;
        std::printf("[6] impulse moved to sample %d (latency %d)\n", peak, rd.latencySamples());
        CHECK(peak == 480, "lookahead delay wrong");
        st.lookahead = false; rd.setSettings(st);
        CHECK(rd.latencySamples() == 0, "latency should be 0 without lookahead");
    }

    // 7. Music sensitivity: target follows the sidechain.
    {
        Settings st; st.musicSens = 50; st.rangeLowDb = -24; st.rangeHighDb = 24; st.speed = 10;
        Rider rd = make(st); double ph = 0;
        float scQuiet = ampForDb(-30);
        runTone(rd, 10.0, ampForDb(-18), &ph, &scQuiet);
        const float t0 = rd.getTargetDb();
        float scLoud = ampForDb(-22);                        // music jumps up 8 dB
        runTone(rd, 1.5, ampForDb(-18), &ph, &scLoud);
        const float t1 = rd.getTargetDb();
        std::printf("[7] target with steady music %.2f, 1.5 s after music +8 dB: %.2f (music active %d)\n",
                    t0, t1, (int)rd.isMusicActive());
        CHECK(std::fabs(t0 - st.targetDb) < 0.5f, "steady music should leave target alone");
        CHECK(t1 - t0 > 2.0f && t1 - t0 < 4.5f, "target should rise ~half of the music jump");
        runTone(rd, 30.0, ampForDb(-18), &ph, &scLoud);
        std::printf("    after 30 s at the new music level: %.2f\n", rd.getTargetDb());
        CHECK(std::fabs(rd.getTargetDb() - st.targetDb) < 0.5f, "target should return once music settles");
    }

    // 8. Read mode plays back external ride exactly.
    {
        Settings st; st.readMode = true; st.externalRideDb = 6.0f;
        Rider rd = make(st);
        Sig s(4800);
        for (int i = 0; i < 4800; ++i) s.l[(size_t)i] = s.r[(size_t)i] = 0.1f;
        rd.process(s.ptrs(), 2, 4800);
        const float g = s.l[4799] / 0.1f;
        std::printf("[8] read mode +6 dB -> gain %.4f (expect %.4f)\n", g, dbToGain(6));
        CHECK(std::fabs(g - dbToGain(6)) < 1e-3f, "read mode gain wrong");
    }

    // 9. Output trim.
    {
        Settings st; st.readMode = true; st.externalRideDb = 0; st.outputDb = -6;
        Rider rd = make(st);
        Sig s(9600);
        for (int i = 0; i < 9600; ++i) s.l[(size_t)i] = s.r[(size_t)i] = 0.5f;
        rd.process(s.ptrs(), 2, 9600);
        // outGain starts at the trim (reset), so it should already be there
        std::printf("[9] output -6 dB -> %.4f (expect %.4f)\n", s.l[9599], 0.5f * dbToGain(-6));
        CHECK(std::fabs(s.l[9599] - 0.5f * dbToGain(-6)) < 1e-3f, "output trim wrong");
    }

    // 10. Stability: noise, extreme settings, mono, odd sample rates.
    {
        std::mt19937 rng(1); std::normal_distribution<float> nd(0, 1);
        bool ok = true;
        for (double sr : { 44100.0, 96000.0, 192000.0 }) {
            for (float speed : { 0.0f, 100.0f }) {
                Settings st; st.speed = speed; st.vocalSens = 100; st.musicSens = 100;
                st.rangeLowDb = -24; st.rangeHighDb = 24; st.lookahead = true; st.targetDb = 0;
                Rider rd; rd.prepare(sr, 1); rd.setSettings(st);
                std::vector<float> x(512), sc(512);
                for (int b = 0; b < 400; ++b) {
                    const float lvl = (b % 50 < 25) ? 4.0f : 1e-6f;
                    for (int i = 0; i < 512; ++i) { x[(size_t)i] = nd(rng) * lvl; sc[(size_t)i] = nd(rng) * (b % 7 ? 1.0f : 0.0f); }
                    float* p[1] = { x.data() }; const float* q[1] = { sc.data() };
                    rd.process(p, 1, 512, q, 1);
                    for (float v : x) if (!std::isfinite(v)) ok = false;
                    if (!std::isfinite(rd.getRideDb()) || rd.getRideDb() > 24.001f || rd.getRideDb() < -24.001f) ok = false;
                }
            }
        }
        std::printf("[10] stability: %s\n", ok ? "ok" : "BAD");
        CHECK(ok, "non-finite output or ride outside range");
    }

    std::printf(failures ? "\n%d FAILURE(S)\n" : "\nAll tests passed\n", failures);
    return failures ? 1 : 0;
}
