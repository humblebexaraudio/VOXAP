#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

#include <array>
#include <functional>

namespace vp
{
    namespace col
    {
        const juce::Colour bg        { 0xff12151a };
        const juce::Colour panel     { 0xff1a1e25 };
        const juce::Colour panelEdge { 0xff2a303a };
        const juce::Colour grid      { 0xff262b34 };
        const juce::Colour text      { 0xffd8dde6 };
        const juce::Colour dim       { 0xff7d8694 };
        const juce::Colour ride      { 0xffffb547 };   // amber: the fader
        const juce::Colour out       { 0xff4fd1c5 };   // teal: output
        const juce::Colour in        { 0xff5a6372 };   // grey: input
        const juce::Colour target    { 0xffe86f8a };   // pink: target
        const juce::Colour engrave   { 0xff33373d };   // lettering cut into the faceplate
        const juce::Colour lcd       { 0xffffc46b };   // amber readouts
        const juce::Colour write     { 0xffff5a5a };
        const juce::Colour read      { 0xff6aa8ff };
    }

    // Faceplate finishes. Only the look changes; the index is saved with the session.
    struct Finish
    {
        const char* name;
        juce::Colour plate;     // mid tone of the brushed metal
        juce::Colour text;      // lettering and printed scales
        juce::Colour shadow;    // 1 px under the lettering (highlight on light plates, shadow on dark)
        float wear;             // darker worn edges and patina (Vintage)
        bool enamel;            // smooth polished gloss instead of brushed metal
        juce::Colour cap;       // knob cap metal
        bool chromeCaps;        // mirror-polished caps (higher contrast)
    };
    // New finishes are only ever appended, so saved sessions keep theirs.
    constexpr int kNumFinishes = 8;
    const Finish& finishFor (int index);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void setFinish (int index) { finishIndex = juce::jlimit (0, kNumFinishes - 1, index); }
        int getFinishIndex() const { return finishIndex; }
        const Finish& finish() const { return finishFor (finishIndex); }

        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                                   bool highlighted, bool down) override;
        void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
        void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
        void drawLabel (juce::Graphics&, juce::Label&) override;
        juce::Label* createSliderTextBox (juce::Slider&) override;

    private:
        int finishIndex = 0;
    };

    const Finish& finishOf (const juce::Component&);   // the finish of the editor a component is in

    juce::Image makeBrushedMetal (int width, int height, const Finish&);
    void engrave (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification,
                  const juce::Font&, const Finish&);
    void drawRecess (juce::Graphics&, juce::Rectangle<float>, float corner, const Finish&);
    void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius, float slotAngle);
    void drawLedLamp (juce::Graphics&, juce::Point<float> centre, float radius, juce::Colour, bool on);

    struct Snapshot
    {
        float in = voxap::kSilenceDb, out = voxap::kSilenceDb, ride = 0.0f, target = -18.0f;
        bool gate = false;
    };

    // Scrolling picture of the last few seconds: input, output, target and the fader move.
    class HistoryView : public juce::Component
    {
    public:
        static constexpr int kPoints = 300;   // 10 s at 30 Hz
        void push (const Snapshot& s, float rangeLow, float rangeHigh);
        void paint (juce::Graphics&) override;

    private:
        std::array<Snapshot, kPoints> data {};
        int head = 0;
        float lo = -9.0f, hi = 9.0f;
    };

    // The rider "fader": shows where the fader is, with the allowed range shaded.
    // In Read mode it can be dragged to ride by hand (and the host records that too).
    class RiderFader : public juce::Component
    {
    public:
        explicit RiderFader (VoxAPProcessor&);
        void update (float rideDb, float rangeLow, float rangeHigh, int mode);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;

    private:
        juce::Rectangle<float> track() const;
        float dbToY (float db) const;
        float yToDb (float y) const;
        void setRideFromY (float y);

        VoxAPProcessor& proc;
        float ride = 0.0f, lo = -9.0f, hi = 9.0f;
        int mode = 0;
        bool dragging = false;
    };

    // FINISH swatches, bottom left of the faceplate.
    class FinishSelector : public juce::Component,
                           public juce::SettableTooltipClient
    {
    public:
        std::function<void (int)> onSelect;
        void setSelected (int index) { selected = index; repaint(); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

    private:
        juce::Rectangle<float> swatch (int index) const;
        int hitTestSwatch (juce::Point<float>) const;
        int selected = 0, hover = -1;
    };

    // Built-in quick instructions, shown over the faceplate.
    class InstructionsPanel : public juce::Component
    {
    public:
        InstructionsPanel();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override { setVisible (false); }

    private:
        juce::TextButton close { "CLOSE" };
    };

    class Knob : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& title);
        void resized() override;
        juce::Slider slider;

    private:
        juce::Label title;
        juce::AudioProcessorValueTreeState::SliderAttachment attachment;
    };
}

class VoxAPEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit VoxAPEditor (VoxAPProcessor&);
    ~VoxAPEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kWidth = 980, kHeight = 620;

private:
    class Content : public juce::Component
    {
    public:
        explicit Content (VoxAPProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void refresh();
        void applyFinish (int index);
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;

    private:
        void showFinishMenu();
        juce::Rectangle<float> logoArea() const { return { 22.0f, 14.0f, 104.0f, 36.0f }; }
        void drawLed (juce::Graphics&, juce::Rectangle<float>, juce::Colour, bool on, const juce::String&);

        VoxAPProcessor& proc;
        vp::HistoryView history;
        vp::RiderFader fader;
        std::array<std::unique_ptr<vp::Knob>, 7> knobs;
        std::array<juce::TextButton, 3> modeButtons;
        juce::ToggleButton lookaheadButton { "Lookahead 10 ms" };
        juce::AudioProcessorValueTreeState::ButtonAttachment lookaheadAttachment;
        vp::FinishSelector finishSelector;
        juce::TextButton helpButton { "? INSTRUCTIONS" };
        vp::InstructionsPanel instructions;

        int finishIndex = -1;
        juce::Image faceplate;
        vp::Snapshot last;
        bool sidechainConnected = false, musicActive = false;
    };

    void timerCallback() override;

    VoxAPProcessor& proc;
    vp::LookAndFeel lnf;
    Content content;
    juce::TooltipWindow tooltips { this, 700 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxAPEditor)
};
