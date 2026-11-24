// VoxAP — automatic vocal level rider.
// DSP core: plain C++17, no JUCE dependency, so it can be unit-tested on its own.
//
// How it works
//   1. A detector measures the vocal's short-term level (weighted RMS, ~50 ms).
//   2. A gate ("Vocal Sensitivity") decides whether that level is singing or
//      just noise, breaths and bleed. While the gate is closed the rider HOLDS
//      its position instead of pushing up the noise floor. It also won't boost
//      into the tail of a word that is dying away.
//   3. While the gate is open the rider moves toward (Target - level), clamped
//      to the Range, at a rate set by Speed. Like a fader, not a compressor:
//      gain moves in dB, smoothly, and never faster than Speed allows.
//   4. With a sidechain (the music bus) and Music Sensitivity > 0, the target
//      follows how loud the music is compared with its own recent average, so
//      the vocal comes up in loud choruses and sits back in quiet verses.
//   5. Lookahead delays the audio by 10 ms so the fader is already moving when
//      a loud word arrives.
//   6. Read mode ignores the detector and plays back an external ride value
//      (the host's automation of the Ride parameter).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace voxap {

constexpr double kPi = 3.14159265358979323846;
constexpr float kSilenceDb = -100.0f;

inline float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }

inline float msToDb(double ms) {
    return ms > 1.0e-10 ? (float)(10.0 * std::log10(ms)) : kSilenceDb;
}

// One-pole coefficient for a time constant in seconds.
inline double onePole(double seconds, double fs) {
    if (seconds <= 0.0) return 1.0;
    return 1.0 - std::exp(-1.0 / (seconds * fs));
}

// Speed control (0 = fastest, 100 = slowest) -> fader time constant in seconds.
// 30 ms ... 1.5 s, exponential. 50 % ≈ 212 ms.
inline double speedToSeconds(float speed) {
    const double s = std::clamp((double)speed, 0.0, 100.0) / 100.0;
    return 0.030 * std::pow(50.0, s);
}

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }

    void setHighpass(double fs, double f, double q) {
        const double w = 2.0 * kPi * f / fs, c = std::cos(w), al = std::sin(w) / (2.0 * q);
        const double a0 = 1.0 + al;
        b0 = (1.0 + c) / 2.0 / a0; b1 = -(1.0 + c) / a0; b2 = b0;
        a1 = -2.0 * c / a0;        a2 = (1.0 - al) / a0;
    }

    void setHighShelf(double fs, double f, double gainDb) {
        const double A = std::pow(10.0, gainDb / 40.0), w = 2.0 * kPi * f / fs;
        const double c = std::cos(w), s = std::sin(w);
        const double al = s / 2.0 * std::sqrt(2.0);                 // shelf slope S = 1
        const double sq = 2.0 * std::sqrt(A) * al;
        const double a0 = (A + 1) - (A - 1) * c + sq;
        b0 = A * ((A + 1) + (A - 1) * c + sq) / a0;
        b1 = -2 * A * ((A - 1) + (A + 1) * c) / a0;
        b2 = A * ((A + 1) + (A - 1) * c - sq) / a0;
        a1 = 2 * ((A - 1) - (A + 1) * c) / a0;
        a2 = ((A + 1) - (A - 1) * c - sq) / a0;
    }

    double process(double x) {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

struct Settings {
    float targetDb      = -18.0f;  // desired vocal level (weighted RMS, dBFS)
    float rangeLowDb    = -9.0f;   // most the rider may cut  (-24 .. 0)
    float rangeHighDb   = 9.0f;    // most the rider may boost (0 .. +24)
    float vocalSens     = 50.0f;   // 0..100: higher = rides quieter passages too
    float musicSens     = 0.0f;    // 0..100: how much the target follows the sidechain
    float speed         = 50.0f;   // 0 = fast, 100 = slow
    float outputDb      = 0.0f;    // output trim
    bool  lookahead     = false;   // 10 ms lookahead (adds latency)
    bool  readMode      = false;   // play back externalRideDb instead of detecting
    float externalRideDb = 0.0f;   // used in read mode
};

class Rider {
public:
    static constexpr double kLookaheadSeconds = 0.010;
    static constexpr double kDetectorSeconds  = 0.050;
    static constexpr double kFastDetSeconds   = 0.010;  // gate / phrase-end detector
    static constexpr float  kGateHysteresisDb = 4.0f;
    static constexpr float  kPhraseEndDropDb  = 6.0f;   // fast level this far under slow = word is ending
    static constexpr double kMusicPrimeSeconds = 0.5;
    static constexpr double kReadSmoothSeconds = 0.005;
    static constexpr double kMusicFastSeconds = 0.400;
    static constexpr double kMusicSlowSeconds = 4.000;
    static constexpr float  kMusicMaxOffsetDb = 12.0f;
    static constexpr float  kMusicFloorDb     = -60.0f;

    void prepare(double sampleRate, int maxChannels) {
        fs = sampleRate;
        numChannels = std::max(1, maxChannels);
        hp.assign((size_t)numChannels, {});
        shelf.assign((size_t)numChannels, {});
        for (int c = 0; c < numChannels; ++c) {
            hp[(size_t)c].setHighpass(fs, 120.0, 0.707);
            shelf[(size_t)c].setHighShelf(fs, 1500.0, 4.0);
        }
        lookaheadSamples = (int)std::lround(kLookaheadSeconds * fs);
        delaySize = lookaheadSamples + 1;
        delay.assign((size_t)(numChannels * delaySize), 0.0f);

        aDet  = onePole(kDetectorSeconds, fs);
        aFast = onePole(kFastDetSeconds, fs);
        aRead = onePole(kReadSmoothSeconds, fs);
        aMusicFast = onePole(kMusicFastSeconds, fs);
        aMusicSlow = onePole(kMusicSlowSeconds, fs);
        aOut  = onePole(0.020, fs);
        musicPrimeSamples = (int)std::lround(kMusicPrimeSeconds * fs);
        reset();
    }

    void reset() {
        for (auto& f : hp) f.reset();
        for (auto& f : shelf) f.reset();
        std::fill(delay.begin(), delay.end(), 0.0f);
        writePos = 0;
        msEnv = 0.0;
        msFast = 0.0;
        rideDb = 0.0;
        gateOpen = false;
        musicFastMs = 0.0;
        musicSlowDb = kMusicFloorDb;
        musicPrimed = false;
        musicPrimeCount = 0;
        outGain = dbToGain(settings.outputDb);
        levelDb = kSilenceDb;
        targetEffDb = settings.targetDb;
        musicActive = false;
    }

    void setSettings(const Settings& s) {
        settings = s;
        const double tau = speedToSeconds(s.speed);
        aRide = onePole(tau, fs);
        aRideCut = onePole(tau * 0.5, fs);   // cut a little faster than boost
    }

    const Settings& getSettings() const { return settings; }

    int latencySamples() const { return settings.lookahead ? lookaheadSamples : 0; }

    // Processes audio in place. `sc` may be null (no sidechain).
    void process(float* const* ch, int numCh, int numSamples,
                 const float* const* sc = nullptr, int numSc = 0) {
        numCh = std::min(numCh, numChannels);
        if (numCh <= 0 || numSamples <= 0) return;

        const int lat = latencySamples();
        const double invCh = 1.0 / numCh;
        const double invSc = numSc > 0 ? 1.0 / numSc : 0.0;
        const double outTarget = dbToGain(settings.outputDb);
        const double musicAmount = std::clamp(settings.musicSens, 0.0f, 100.0f) / 100.0;
        const float gateBelowTarget = 6.0f + 0.36f * std::clamp(settings.vocalSens, 0.0f, 100.0f);
        const float lo = std::min(0.0f, settings.rangeLowDb);
        const float hi = std::max(0.0f, settings.rangeHighDb);

        for (int i = 0; i < numSamples; ++i) {
            // --- detector (weighted mean square across channels) ---
            double ms = 0.0;
            for (int c = 0; c < numCh; ++c) {
                const double w = shelf[(size_t)c].process(hp[(size_t)c].process(ch[c][i]));
                ms += w * w;
            }
            msEnv  += (ms * invCh - msEnv) * aDet;
            msFast += (ms * invCh - msFast) * aFast;
            levelDb = msToDb(msEnv);
            const float fastDb = msToDb(msFast);

            // --- music (sidechain) follower ---
            double musicOffset = 0.0;
            if (sc != nullptr && numSc > 0) {
                double sms = 0.0;
                for (int c = 0; c < numSc; ++c) sms += (double)sc[c][i] * sc[c][i];
                musicFastMs += (sms * invSc - musicFastMs) * aMusicFast;
                const float musicDb = msToDb(musicFastMs);
                if (musicDb > kMusicFloorDb) {
                    musicActive = true;
                    if (!musicPrimed) {
                        // Let the follower settle for a moment after music starts,
                        // then take that as the reference level.
                        musicSlowDb = musicDb;
                        if (++musicPrimeCount >= musicPrimeSamples) musicPrimed = true;
                    }
                    musicSlowDb += (musicDb - musicSlowDb) * aMusicSlow;
                    if (musicPrimed)
                        musicOffset = std::clamp((double)(musicDb - musicSlowDb),
                                             (double)-kMusicMaxOffsetDb, (double)kMusicMaxOffsetDb)
                                  * musicAmount;
                } else {
                    musicActive = false;
                    musicPrimed = false;
                    musicPrimeCount = 0;
                }
            } else {
                musicActive = false;
            }
            targetEffDb = settings.targetDb + (float)musicOffset;

            // --- gate (fast detector, with hysteresis) ---
            const float gateThr = targetEffDb - gateBelowTarget;
            if (fastDb > gateThr) gateOpen = true;
            else if (fastDb < gateThr - kGateHysteresisDb) gateOpen = false;

            // A word or phrase is ending when the fast level has fallen well
            // under the slow one. Don't chase that decay upward.
            const bool phraseEnding = fastDb < levelDb - kPhraseEndDropDb;

            // --- fader ---
            if (settings.readMode) {
                const double want = std::clamp((double)settings.externalRideDb, -24.0, 24.0);
                rideDb += (want - rideDb) * aRead;
            } else if (gateOpen) {
                const double want = std::clamp((double)(targetEffDb - levelDb), (double)lo, (double)hi);
                if (want < rideDb)       rideDb += (want - rideDb) * aRideCut;
                else if (!phraseEnding)  rideDb += (want - rideDb) * aRide;
            } else {
                // Hold, but respect a range that was narrowed while holding.
                rideDb = std::clamp(rideDb, (double)lo, (double)hi);
            }

            outGain += (outTarget - outGain) * aOut;
            const float g = (float)(std::exp(rideDb * 0.11512925464970229) * outGain);

            // --- lookahead delay + apply gain ---
            for (int c = 0; c < numCh; ++c) {
                float x = ch[c][i];
                if (lat > 0) {
                    float* line = &delay[(size_t)(c * delaySize)];
                    line[writePos] = x;
                    int readPos = writePos - lat;
                    if (readPos < 0) readPos += delaySize;
                    x = line[readPos];
                }
                ch[c][i] = x * g;
            }
            if (lat > 0) writePos = (writePos + 1) % delaySize;
        }
    }

    // --- metering (read after process) ---
    float getLevelDb()     const { return levelDb; }
    float getRideDb()      const { return (float)rideDb; }
    float getTargetDb()    const { return targetEffDb; }
    bool  isGateOpen()     const { return gateOpen; }
    bool  isMusicActive()  const { return musicActive; }
    float getOutputLevelDb() const {
        return levelDb <= kSilenceDb + 1.0f ? kSilenceDb
             : levelDb + (float)rideDb + settings.outputDb;
    }

private:
    Settings settings;
    double fs = 48000.0;
    int numChannels = 2;

    std::vector<Biquad> hp, shelf;
    std::vector<float> delay;
    int delaySize = 1, writePos = 0, lookaheadSamples = 0;

    double aDet = 0, aFast = 0, aRide = 0, aRideCut = 0, aRead = 0, aOut = 0;
    double aMusicFast = 0, aMusicSlow = 0;

    double msEnv = 0.0, msFast = 0.0, rideDb = 0.0, outGain = 1.0;
    bool gateOpen = false;


    double musicFastMs = 0.0;
    float musicSlowDb = kMusicFloorDb;
    bool musicPrimed = false, musicActive = false;
    int musicPrimeCount = 0, musicPrimeSamples = 1;

    float levelDb = kSilenceDb, targetEffDb = -18.0f;
};

} // namespace voxap
