#include "PluginEditor.h"
#include "BexarLogo.h"

#include <vector>

using namespace juce;

namespace vp
{
//==============================================================================
// ---- finishes -----------------------------------------------------------------
const Finish& finishFor (int index)
{
    static const Finish finishes[kNumFinishes] =
    {
        //  name                     plate                 lettering             under-lettering                    wear  enamel knob caps                   chrome
        { "Silver",                Colour (0xffc5c9cf), Colour (0xff23262b), Colours::white.withAlpha (0.55f), 0.0f, false, Colour (0xffd3d7dc), false },
        { "Gunmetal Blue",         Colour (0xff46546a), Colour (0xffeef2f7), Colours::black.withAlpha (0.55f), 0.0f, false, Colour (0xff8d9db5), false },
        { "Burnt Orange",          Colour (0xffb5561f), Colour (0xfffff5ec), Colours::black.withAlpha (0.45f), 0.0f, false, Colour (0xffc99561), false },
        { "Vintage",               Colour (0xffcbb68b), Colour (0xff3a2915), Colours::white.withAlpha (0.35f), 1.0f, false, Colour (0xffd8b872), false },
        { "Glacier Blue",          Colour (0xffa9c8dc), Colour (0xff17284a), Colours::white.withAlpha (0.50f), 0.0f, false, Colour (0xffe4ebf1), false },
        { "Pecan",                 Colour (0xff7a5539), Colour (0xfff2e6cf), Colours::black.withAlpha (0.45f), 0.0f, false, Colour (0xffcd8759), false },
        { "Polished Enamel Cream", Colour (0xffece2cb), Colour (0xff3a2915), Colours::white.withAlpha (0.60f), 0.0f, true,  Colour (0xffe9edf2), true  },
        { "Polished Enamel Black", Colour (0xff16171a), Colour (0xfff0e6cf), Colours::black.withAlpha (0.70f), 0.0f, true,  Colour (0xffe9edf2), true  },
    };
    return finishes[jlimit (0, kNumFinishes - 1, index)];
}

const Finish& finishOf (const Component& c)
{
    if (auto* l = dynamic_cast<const LookAndFeel*> (&c.getLookAndFeel()))
        return l->finish();
    return finishFor (0);
}

// ---- faceplate helpers ------------------------------------------------------
// Polished enamel: smooth gloss paint with a fine orange-peel texture, a clear-coat
// sheen along the top and two soft studio reflections. No brushed grain.
static Image makeEnamel (int w, int h, const Finish& fin)
{
    Image img (Image::RGB, w, h, false);
    {
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        Random rng (0xe4a3);
        const bool dark = fin.plate.getPerceivedBrightness() < 0.3f;
        for (int y = 0; y < h; ++y)
        {
            const float shade = 1.0f + (dark ? 0.10f : 0.04f) * (0.5f - (float) y / (float) h);
            for (int x = 0; x < w; ++x)
            {
                const float k = shade + (rng.nextFloat() - 0.5f) * 0.012f;   // orange peel
                auto ch = [&] (float c) { return jlimit (0.0f, 1.0f, dark ? c * k + (k - 1.0f) * 0.08f : c * k); };
                bd.setPixelColour (x, y, Colour::fromFloatRGBA (ch (fin.plate.getFloatRed()), ch (fin.plate.getFloatGreen()),
                                                                ch (fin.plate.getFloatBlue()), 1.0f));
            }
        }
    }

    Graphics g (img);
    const auto r = img.getBounds().toFloat();
    const bool dark = fin.plate.getPerceivedBrightness() < 0.3f;
    const float a = dark ? 1.0f : 0.55f;

    // clear-coat sheen along the top edge
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.16f * a), 0.0f, 0.0f,
                                       Colours::white.withAlpha (0.0f), 0.0f, r.getHeight() * 0.22f, false));
    g.fillRect (r.withHeight (r.getHeight() * 0.22f));

    // two soft-box reflections, slanted, upper left and right
    auto softbox = [&] (float cx, float width, float alpha)
    {
        Path p;
        p.addRoundedRectangle (cx - width * 0.5f, -r.getHeight() * 0.1f, width, r.getHeight() * 0.75f, width * 0.4f);
        p.applyTransform (AffineTransform::shear (-0.18f, 0.0f).translated (r.getHeight() * 0.05f, 0.0f));
        g.setGradientFill (ColourGradient (Colours::white.withAlpha (alpha * a), 0.0f, 0.0f,
                                           Colours::white.withAlpha (0.0f), 0.0f, r.getHeight() * 0.7f, false));
        g.fillPath (p);
    };
    softbox (r.getWidth() * 0.24f, r.getWidth() * 0.10f, 0.09f);
    softbox (r.getWidth() * 0.70f, r.getWidth() * 0.06f, 0.06f);

    // slightly deeper colour toward the bottom, as gloss paint pools
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.0f), 0.0f, r.getHeight() * 0.6f,
                                       Colours::black.withAlpha (dark ? 0.25f : 0.08f), 0.0f, r.getHeight(), false));
    g.fillRect (r.withTrimmedTop (r.getHeight() * 0.6f));
    return img;
}

Image makeBrushedMetal (int w, int h, const Finish& fin)
{
    if (fin.enamel)
        return makeEnamel (w, h, fin);

    Image img (Image::RGB, w, h, false);
    Image::BitmapData bd (img, Image::BitmapData::writeOnly);
    Random rng (0x5eed);
    std::vector<float> row ((size_t) w);

    for (int y = 0; y < h; ++y)
    {
        // Every row is one "brush stroke": its own tone, plus noise smeared along x.
        const float rowTone = (rng.nextFloat() - 0.5f) * 0.06f;
        float v = 0.0f;
        for (int x = 0; x < w; ++x)
        {
            v += ((rng.nextFloat() - 0.5f) - v) * 0.03f;
            row[(size_t) x] = v;
        }
        const float shade = 0.76f - 0.07f * (float) y / (float) h;     // lit from above
        for (int x = 0; x < w; ++x)
        {
            const float sheen = 0.045f * std::sin ((float) x / (float) w * 3.2f + 0.6f);
            const float b = shade + rowTone + row[(size_t) x] * 0.5f + sheen
                          + (rng.nextFloat() - 0.5f) * 0.025f;
            const float k = b / 0.74f;   // brightness relative to the finish's mid tone
            bd.setPixelColour (x, y, Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, fin.plate.getFloatRed()   * k),
                                                            jlimit (0.0f, 1.0f, fin.plate.getFloatGreen() * k),
                                                            jlimit (0.0f, 1.0f, fin.plate.getFloatBlue()  * k), 1.0f));
        }
    }

    if (fin.wear > 0.0f)
    {
        // Aged plate: darker worn edges and soft patches of patina.
        Graphics g (img);
        const auto r = img.getBounds().toFloat();
        const auto edge = fin.plate.darker (1.2f);
        g.setGradientFill (ColourGradient (Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                           edge.withAlpha (0.55f * fin.wear), 0.0f, 0.0f, true));
        g.fillRect (r);
        const float band = (float) h * 0.035f;
        for (int i = 0; i < 4; ++i)
        {
            const auto side = i == 0 ? r.withHeight (band) : i == 1 ? r.withTrimmedTop (r.getHeight() - band)
                            : i == 2 ? r.withWidth (band) : r.withTrimmedLeft (r.getWidth() - band);
            g.setColour (edge.withAlpha (0.12f * fin.wear));
            g.fillRect (side);
        }
        Random pr (0xa9ed);
        for (int i = 0; i < 70; ++i)
        {
            const float cx = pr.nextFloat() * r.getWidth(), cy = pr.nextFloat() * r.getHeight();
            const float rad = (float) h * (0.01f + pr.nextFloat() * 0.06f);
            const auto tint = (i % 3 == 0) ? Colour (0xff5c6b4a) : fin.plate.darker (0.6f);   // a little green verdigris
            g.setGradientFill (ColourGradient (tint.withAlpha (0.10f * fin.wear), cx, cy,
                                               tint.withAlpha (0.0f), cx + rad, cy, true));
            g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        }
    }
    return img;
}

void engrave (Graphics& g, const String& t, Rectangle<float> r, Justification j, const Font& f,
              const Finish& fin)
{
    g.setFont (f);
    g.setColour (fin.shadow);
    g.drawText (t, r.translated (0.0f, 1.0f), j);
    g.setColour (fin.text);
    g.drawText (t, r, j);
}

// A window cut into the faceplate: dark lip on top, catching light at the bottom.
void drawRecess (Graphics& g, Rectangle<float> r, float corner, const Finish& fin)
{
    const auto outer = r.expanded (4.0f);
    const bool dark = fin.plate.getPerceivedBrightness() < 0.25f;
    g.setGradientFill (ColourGradient (dark ? Colour (0xff000000) : fin.plate.darker (0.9f), 0.0f, outer.getY(),
                                       dark ? Colour (0xff4c5058) : fin.plate.brighter (0.6f), 0.0f, outer.getBottom(), false));
    g.fillRoundedRectangle (outer, corner + 3.0f);
    g.setColour (Colour (0xff07080a));
    g.fillRoundedRectangle (r.expanded (1.0f), corner + 1.0f);
}

void drawScrew (Graphics& g, Point<float> c, float r, float slotAngle)
{
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (Rectangle<float> (r * 2.0f + 2.0f, r * 2.0f + 2.0f).withCentre (c.translated (0.0f, 1.0f)));
    g.setGradientFill (ColourGradient (Colour (0xfff4f5f7), c.x - r * 0.5f, c.y - r * 0.6f,
                                       Colour (0xff6f757d), c.x + r, c.y + r, true));
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (Colour (0xff3b3f45));
    g.drawEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c), 0.8f);
    const auto d = Point<float> (std::cos (slotAngle), std::sin (slotAngle)) * (r * 0.75f);
    g.setColour (Colour (0xff2a2d32));
    g.drawLine (Line<float> (c - d, c + d), r * 0.32f);
    g.setColour (Colours::white.withAlpha (0.45f));
    g.drawLine (Line<float> ((c - d).translated (0.0f, r * 0.2f), (c + d).translated (0.0f, r * 0.2f)), 0.6f);
}

// A little LED in a chrome bezel.
void drawLedLamp (Graphics& g, Point<float> c, float r, Colour colour, bool on)
{
    g.setGradientFill (ColourGradient (Colour (0xfff0f2f4), c.x, c.y - r - 2.0f,
                                       Colour (0xff5d636b), c.x, c.y + r + 2.0f, false));
    g.fillEllipse (Rectangle<float> ((r + 2.5f) * 2.0f, (r + 2.5f) * 2.0f).withCentre (c));
    if (on)
    {
        g.setGradientFill (ColourGradient (colour.brighter (0.6f), c.x - r * 0.3f, c.y - r * 0.4f,
                                           colour.darker (0.3f), c.x + r, c.y + r, true));
        g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
        g.setColour (colour.withAlpha (0.28f));
        g.fillEllipse (Rectangle<float> (r * 4.0f, r * 4.0f).withCentre (c));
    }
    else
    {
        g.setColour (colour.darker (0.85f).withSaturation (0.4f));
        g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    }
    g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.25f));
    g.fillEllipse (Rectangle<float> (r * 0.7f, r * 0.5f).withCentre (c.translated (-r * 0.3f, -r * 0.4f)));
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId,       col::lcd);
    setColour (Slider::textBoxOutlineColourId,    Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId,               col::engrave);
    setColour (TextEditor::backgroundColourId,    Colour (0xff0c0e11));
    setColour (TextEditor::textColourId,          col::lcd);
    setColour (TextEditor::highlightColourId,     col::ride.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId,     col::lcd);
}

// Machined silver knob: knurled skirt, spun-metal face (the light stays put while
// the knob turns, like the real thing), engraved pointer. A printed scale and a
// thin coloured arc sit on the faceplate around it.
void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                    float a0, float a1, Slider& s)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = a0 + pos * (a1 - a0);
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    auto polar = [c] (float a, float rad) { return c.getPointOnCircumference (rad, a); };

    // printed scale
    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (a1 - a0) * (float) i / 10.0f;
        const float len = (i % 5 == 0) ? 6.0f : 3.5f;
        g.setColour (finish().shadow);
        g.drawLine (Line<float> (polar (a, r - len).translated (0.0f, 1.0f), polar (a, r).translated (0.0f, 1.0f)), 1.0f);
        g.setColour (finish().text);
        g.drawLine (Line<float> (polar (a, r - len), polar (a, r)), i % 5 == 0 ? 1.6f : 1.1f);
    }

    // value arc (from the centre for bipolar knobs)
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? a0 + (float) s.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
    const float arcR = r - 10.0f;
    Path groove;
    groove.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.strokePath (groove, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    if (std::abs (angle - from) > 0.001f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0, jmin (from, angle), jmax (from, angle), true);
        g.setColour (accent.darker (0.15f));
        g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float kr = r - 15.0f;        // skirt radius
    const float fr = kr * 0.84f;       // face radius

    // drop shadow
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillEllipse (Rectangle<float> (kr * 2.0f + 8.0f, kr * 2.0f + 8.0f).withCentre (c.translated (0.0f, 4.0f)));
    g.setColour (Colours::black.withAlpha (0.3f));
    g.fillEllipse (Rectangle<float> (kr * 2.0f + 2.0f, kr * 2.0f + 2.0f).withCentre (c.translated (0.0f, 2.0f)));

    // knurled skirt
    g.setGradientFill (ColourGradient (Colour (0xffd9dde2), c.x, c.y - kr, Colour (0xff6c727a), c.x, c.y + kr, false));
    g.fillEllipse (Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c));
    for (int i = 0; i < 60; ++i)
    {
        const float a = angle + MathConstants<float>::twoPi * (float) i / 60.0f;
        g.setColour (Colours::black.withAlpha (0.32f));
        g.drawLine (Line<float> (polar (a, fr + 0.5f), polar (a, kr - 0.6f)), 1.1f);
    }
    g.setColour (Colour (0xff3c4047));
    g.drawEllipse (Rectangle<float> (kr * 2.0f, kr * 2.0f).withCentre (c), 0.9f);

    // spun face: brightness depends on angle relative to the light, not the knob
    const int slices = 96;
    for (int i = 0; i < slices; ++i)
    {
        const float t0 = MathConstants<float>::twoPi * (float) i / (float) slices;
        const float t1 = t0 + MathConstants<float>::twoPi / (float) slices + 0.01f;
        const float tm = 0.5f * (t0 + t1);
        const auto& fin = finish();
        const float b = fin.chromeCaps ? 0.62f + 0.36f * std::cos (2.0f * (tm - 0.5f)) + 0.05f * std::cos (tm)
                                       : 0.70f + 0.20f * std::cos (2.0f * (tm - 0.5f)) + 0.06f * std::cos (tm);
        const float k = b / 0.82f;
        Path wedge;
        wedge.addPieSegment (Rectangle<float> (fr * 2.0f, fr * 2.0f).withCentre (c), t0, t1, 0.0f);
        g.setColour (Colour::fromFloatRGBA (jlimit (0.0f, 1.0f, fin.cap.getFloatRed() * k),
                                            jlimit (0.0f, 1.0f, fin.cap.getFloatGreen() * k),
                                            jlimit (0.0f, 1.0f, fin.cap.getFloatBlue() * k), 1.0f));
        g.fillPath (wedge);
    }
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.25f), c.x, c.y - fr,
                                       Colours::black.withAlpha (0.12f), c.x, c.y + fr, false));
    g.fillEllipse (Rectangle<float> (fr * 2.0f, fr * 2.0f).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.6f));
    g.drawEllipse (Rectangle<float> (fr * 2.0f, fr * 2.0f).withCentre (c).reduced (0.5f), 0.8f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawEllipse (Rectangle<float> (fr * 2.0f, fr * 2.0f).withCentre (c).expanded (0.5f), 0.8f);

    // engraved pointer
    const auto p0 = polar (angle, fr * 0.30f), p1 = polar (angle, fr * 0.90f);
    g.setColour (Colours::white.withAlpha (0.6f));
    g.drawLine (Line<float> (p0.translated (0.6f, 0.8f), p1.translated (0.6f, 0.8f)), 2.4f);
    g.setColour (Colour (0xff1b1d21));
    g.drawLine (Line<float> (p0, p1), 2.6f);
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool hi, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    const auto accent = b.findColour (TextButton::buttonOnColourId);

    // bezel cut into the plate
    g.setGradientFill (ColourGradient (Colour (0xff4a4f57), 0.0f, r.getY() - 1.5f,
                                       Colour (0xffeef0f3), 0.0f, r.getBottom() + 1.5f, false));
    g.fillRoundedRectangle (r.expanded (1.5f), 6.0f);

    // anodised cap
    const auto face = r.reduced (1.5f).translated (0.0f, down ? 0.8f : 0.0f);
    g.setGradientFill (ColourGradient (Colour (hi ? 0xff464b54 : 0xff3c4048), 0.0f, face.getY(),
                                       Colour (0xff1c1f24), 0.0f, face.getBottom(), false));
    g.fillRoundedRectangle (face, 4.5f);
    g.setColour (Colours::white.withAlpha (0.14f));
    g.drawHorizontalLine ((int) face.getY() + 1, face.getX() + 4.0f, face.getRight() - 4.0f);

    if (! (bool) b.getProperties()["noLed"])
        drawLedLamp (g, { face.getX() + 13.0f, face.getCentreY() }, 3.2f, accent, on);
}

void LookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool down)
{
    auto r = b.getLocalBounds().toFloat().withTrimmedLeft ((bool) b.getProperties()["noLed"] ? 0.0f : 18.0f)
                                    .translated (0.0f, down ? 0.8f : 0.0f);
    g.setFont (FontOptions (13.0f, Font::bold));
    g.setColour (b.getToggleState() ? b.findColour (TextButton::buttonOnColourId).brighter (0.2f) : Colour (0xffa4abb5));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

void LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const auto lamp = r.removeFromLeft (r.getHeight());
    drawLedLamp (g, lamp.getCentre(), 5.0f, col::ride, b.getToggleState());
    engrave (g, b.getButtonText().toUpperCase(), r.withTrimmedLeft (2.0f), Justification::centredLeft,
             FontOptions (12.0f, Font::bold), finish());
}

void LookAndFeel::drawLabel (Graphics& g, Label& l)
{
    // Slider value boxes: small amber readouts set into the plate.
    if (dynamic_cast<Slider*> (l.getParentComponent()) != nullptr)
    {
        const auto r = l.getLocalBounds().toFloat().reduced (10.0f, 1.0f);
        g.setColour (Colours::white.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 3.0f);
        g.setColour (Colour (0xff0c0e11));
        g.fillRoundedRectangle (r, 3.0f);
        if (! l.isBeingEdited())
        {
            g.setColour (col::lcd);
            g.setFont (FontOptions (12.5f, Font::bold));
            g.drawText (l.getText(), r, Justification::centred);
        }
        return;
    }

    if ((bool) l.getProperties()["engraved"])
    {
        engrave (g, l.getText(), l.getLocalBounds().toFloat(), l.getJustificationType(), l.getFont(), finish());
        return;
    }

    LookAndFeel_V4::drawLabel (g, l);
}

Label* LookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (FontOptions (12.5f, Font::bold));
    l->setJustificationType (Justification::centred);
    return l;
}
//==============================================================================
void HistoryView::push (const Snapshot& s, float rangeLow, float rangeHigh)
{
    data[(size_t) head] = s;
    head = (head + 1) % kPoints;
    lo = rangeLow;
    hi = rangeHigh;
    repaint();
}

void HistoryView::paint (Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);

    area = area.reduced (14.0f, 12.0f);
    area.removeFromTop (16.0f);                          // legend
    area.removeFromLeft (30.0f);                         // axis labels
    auto levels = area.removeFromTop (area.getHeight() * 0.64f);
    area.removeFromTop (10.0f);
    auto rideLane = area;

    const float minDb = -60.0f, maxDb = 0.0f;
    auto levelY = [&] (float db) { return jmap (jlimit (minDb, maxDb, db), minDb, maxDb, levels.getBottom(), levels.getY()); };
    const float span = jmax (6.0f, jmax (-lo, hi));
    auto rideY  = [&] (float db) { return jmap (jlimit (-span, span, db), -span, span, rideLane.getBottom(), rideLane.getY()); };
    auto xAt    = [&] (int i)    { return levels.getX() + levels.getWidth() * (float) i / (float) (kPoints - 1); };
    auto at     = [&] (int i) -> const Snapshot& { return data[(size_t) ((head + i) % kPoints)]; };

    // grid + labels
    g.setFont (FontOptions (11.0f));
    for (float db = 0.0f; db >= minDb; db -= 12.0f)
    {
        const float y = levelY (db);
        g.setColour (col::grid);
        g.drawHorizontalLine ((int) y, levels.getX(), levels.getRight());
        g.setColour (col::dim);
        g.drawText (String ((int) db), Rectangle<float> (levels.getX() - 34, y - 7, 28, 14), Justification::centredRight);
    }

    // gate-closed regions (the rider is holding)
    g.setColour (Colours::black.withAlpha (0.22f));
    for (int i = 0; i < kPoints; ++i)
    {
        if (at (i).gate) continue;
        int j = i;
        while (j + 1 < kPoints && ! at (j + 1).gate) ++j;
        g.fillRect (Rectangle<float>::leftTopRightBottom (xAt (i), levels.getY(), xAt (j + 1 < kPoints ? j + 1 : j), levels.getBottom()));
        i = j;
    }

    // input (filled)
    Path inPath;
    inPath.startNewSubPath (xAt (0), levels.getBottom());
    for (int i = 0; i < kPoints; ++i) inPath.lineTo (xAt (i), levelY (at (i).in));
    inPath.lineTo (xAt (kPoints - 1), levels.getBottom());
    inPath.closeSubPath();
    g.setColour (col::in.withAlpha (0.55f));
    g.fillPath (inPath);

    // target
    Path tPath;
    for (int i = 0; i < kPoints; ++i)
        i == 0 ? tPath.startNewSubPath (xAt (i), levelY (at (i).target)) : tPath.lineTo (xAt (i), levelY (at (i).target));
    Path dashed;
    const float dashes[] = { 6.0f, 4.0f };
    PathStrokeType (1.4f).createDashedStroke (dashed, tPath, dashes, 2);
    g.setColour (col::target);
    g.fillPath (dashed);

    // output
    Path oPath;
    for (int i = 0; i < kPoints; ++i)
        i == 0 ? oPath.startNewSubPath (xAt (i), levelY (at (i).out)) : oPath.lineTo (xAt (i), levelY (at (i).out));
    g.setColour (col::out);
    g.strokePath (oPath, PathStrokeType (1.8f, PathStrokeType::curved));

    // ride lane
    g.setColour (col::grid);
    g.drawHorizontalLine ((int) rideY (0.0f), rideLane.getX(), rideLane.getRight());
    g.setColour (col::dim);
    g.drawText ("+" + String ((int) span), Rectangle<float> (rideLane.getX() - 34, rideLane.getY() - 2, 28, 14), Justification::centredRight);
    g.drawText ("0",                       Rectangle<float> (rideLane.getX() - 34, rideY (0) - 7, 28, 14), Justification::centredRight);
    g.drawText ("-" + String ((int) span), Rectangle<float> (rideLane.getX() - 34, rideLane.getBottom() - 12, 28, 14), Justification::centredRight);

    // allowed range
    g.setColour (col::ride.withAlpha (0.06f));
    g.fillRect (Rectangle<float>::leftTopRightBottom (rideLane.getX(), rideY (hi), rideLane.getRight(), rideY (lo)));

    Path rPath, rFill;
    rFill.startNewSubPath (xAt (0), rideY (0));
    for (int i = 0; i < kPoints; ++i)
    {
        const float y = rideY (at (i).ride);
        i == 0 ? rPath.startNewSubPath (xAt (i), y) : rPath.lineTo (xAt (i), y);
        rFill.lineTo (xAt (i), y);
    }
    rFill.lineTo (xAt (kPoints - 1), rideY (0));
    rFill.closeSubPath();
    g.setColour (col::ride.withAlpha (0.18f));
    g.fillPath (rFill);
    g.setColour (col::ride);
    g.strokePath (rPath, PathStrokeType (2.0f, PathStrokeType::curved));

    // legend
    auto leg = getLocalBounds().toFloat().reduced (16.0f, 8.0f).removeFromTop (16.0f);
    leg.removeFromLeft (leg.getWidth() - 330.0f);
    auto item = [&] (Colour c, const String& t)
    {
        auto r = leg.removeFromLeft (82.0f);
        g.setColour (c);
        g.fillRoundedRectangle (r.removeFromLeft (10.0f).withSizeKeepingCentre (10.0f, 3.0f), 1.5f);
        g.setColour (col::dim);
        g.drawText (t, r.withTrimmedLeft (5.0f), Justification::centredLeft);
    };
    item (col::in, "Input");
    item (col::target, "Target");
    item (col::out, "Output");
    item (col::ride, "Ride");
}

//==============================================================================
RiderFader::RiderFader (VoxAPProcessor& p) : proc (p) {}

void RiderFader::update (float r, float l, float h, int m)
{
    ride = r; lo = l; hi = h; mode = m;
    setMouseCursor (mode == VoxAPProcessor::Read ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
    repaint();
}

Rectangle<float> RiderFader::track() const
{
    auto r = getLocalBounds().toFloat().reduced (10.0f);
    r.removeFromTop (34.0f);
    r.removeFromBottom (40.0f);
    return r.withSizeKeepingCentre (14.0f, r.getHeight());
}

float RiderFader::dbToY (float db) const
{
    const auto t = track();
    return jmap (jlimit (-24.0f, 24.0f, db), -24.0f, 24.0f, t.getBottom(), t.getY());
}

float RiderFader::yToDb (float y) const
{
    const auto t = track();
    return jlimit (-24.0f, 24.0f, jmap (y, t.getBottom(), t.getY(), -24.0f, 24.0f));
}

void RiderFader::paint (Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (area, 8.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);

    g.setColour (col::dim);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText ("RIDER", area.removeFromTop (30.0f), Justification::centred);

    const auto t = track();
    g.setFont (FontOptions (11.0f));
    for (int db = -24; db <= 24; db += 6)
    {
        const float y = dbToY ((float) db);
        g.setColour (col::grid.brighter (db == 0 ? 0.6f : 0.0f));
        g.drawHorizontalLine ((int) y, t.getX() - 16, t.getX() - 4);
        g.drawHorizontalLine ((int) y, t.getRight() + 4, t.getRight() + 16);
        g.setColour (col::dim);
        g.drawText ((db > 0 ? "+" : "") + String (db), Rectangle<float> (t.getRight() + 18, y - 7, 34, 14), Justification::centredLeft);
    }

    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (t, 4.0f);

    // allowed range
    g.setColour (col::ride.withAlpha (0.18f));
    g.fillRoundedRectangle (Rectangle<float>::leftTopRightBottom (t.getX(), dbToY (hi), t.getRight(), dbToY (lo)), 3.0f);

    // movement from 0
    const float y0 = dbToY (0.0f), yr = dbToY (ride);
    g.setColour (col::ride.withAlpha (0.7f));
    g.fillRect (Rectangle<float>::leftTopRightBottom (t.getX() + 4, jmin (y0, yr), t.getRight() - 4, jmax (y0, yr)));

    // fader cap
    auto cap = Rectangle<float> (t.getCentreX() - 26, yr - 11, 52, 22);
    g.setGradientFill (ColourGradient (Colour (0xff4a515e), cap.getX(), cap.getY(),
                                       Colour (0xff23272f), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, 4.0f);
    g.setColour (mode == VoxAPProcessor::Read ? col::read : mode == VoxAPProcessor::Write ? col::write : col::ride);
    g.fillRect (cap.withSizeKeepingCentre (cap.getWidth() - 10, 2.0f));
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (cap, 4.0f, 1.0f);

    // readout
    auto readout = getLocalBounds().toFloat().removeFromBottom (40.0f);
    g.setColour (col::ride);
    g.setFont (FontOptions (20.0f, Font::bold));
    g.drawText ((ride >= 0.05f ? "+" : "") + String (ride, 1) + " dB", readout, Justification::centred);
}

void RiderFader::setRideFromY (float y)
{
    if (auto* p = proc.apvts.getParameter ("ride"))
        p->setValueNotifyingHost (p->convertTo0to1 (yToDb (y)));
}

void RiderFader::mouseDown (const MouseEvent& e)
{
    if (mode != VoxAPProcessor::Read) return;
    if (auto* p = proc.apvts.getParameter ("ride"))
    {
        p->beginChangeGesture();
        dragging = true;
        setRideFromY ((float) e.position.y);
    }
}

void RiderFader::mouseDrag (const MouseEvent& e)
{
    if (dragging) setRideFromY ((float) e.position.y);
}

void RiderFader::mouseUp (const MouseEvent&)
{
    if (! dragging) return;
    if (auto* p = proc.apvts.getParameter ("ride")) p->endChangeGesture();
    dragging = false;
}

void RiderFader::mouseDoubleClick (const MouseEvent&)
{
    if (mode != VoxAPProcessor::Read) return;
    if (auto* p = proc.apvts.getParameter ("ride"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
        p->endChangeGesture();
    }
}

//==============================================================================
Rectangle<float> FinishSelector::swatch (int i) const
{
    return { 58.0f + (float) i * 21.0f, (float) getHeight() * 0.5f - 6.5f, 13.0f, 13.0f };
}

int FinishSelector::hitTestSwatch (Point<float> p) const
{
    for (int i = 0; i < kNumFinishes; ++i)
        if (swatch (i).expanded (4.0f).contains (p))
            return i;
    return -1;
}

void FinishSelector::paint (Graphics& g)
{
    const auto& fin = finishOf (*this);
    engrave (g, "FINISH", getLocalBounds().toFloat().withWidth (54.0f), Justification::centredLeft,
             FontOptions (11.5f, Font::bold), fin);

    for (int i = 0; i < kNumFinishes; ++i)
    {
        const auto r = swatch (i);
        const auto plate = finishFor (i).plate;
        // chrome bezel
        g.setGradientFill (ColourGradient (Colour (0xfff0f2f4), r.getX(), r.getY() - 2.0f,
                                           Colour (0xff5d636b), r.getX(), r.getBottom() + 2.0f, false));
        g.fillEllipse (r.expanded (2.5f));
        // a little disc of that finish
        g.setGradientFill (ColourGradient (plate.brighter (0.35f), r.getX(), r.getY(),
                                           plate.darker (0.35f), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        if (finishFor (i).enamel)   // gloss highlight on the enamel swatches
        {
            g.setColour (Colours::white.withAlpha (0.55f));
            g.fillEllipse (Rectangle<float> (r.getWidth() * 0.45f, r.getHeight() * 0.3f)
                               .withCentre (r.getCentre().translated (-r.getWidth() * 0.15f, -r.getHeight() * 0.22f)));
        }
        if (i == selected)
        {
            g.setColour (col::lcd);
            g.drawEllipse (r.expanded (4.5f), 1.8f);
        }
        else if (i == hover)
        {
            g.setColour (fin.text.withAlpha (0.5f));
            g.drawEllipse (r.expanded (4.5f), 1.0f);
        }
    }

    // name of the selected (or hovered) finish beside the row
    const int shown = hover >= 0 ? hover : selected;
    const float x = swatch (kNumFinishes - 1).getRight() + 14.0f;
    engrave (g, String (finishFor (shown).name).toUpperCase(),
             getLocalBounds().toFloat().withTrimmedLeft (x), Justification::centredLeft,
             FontOptions (11.0f, Font::bold), fin);
}

void FinishSelector::mouseDown (const MouseEvent& e)
{
    const int i = hitTestSwatch (e.position);
    if (i >= 0 && onSelect)
        onSelect (i);
}

void FinishSelector::mouseMove (const MouseEvent& e)
{
    const int i = hitTestSwatch (e.position);
    if (i != hover)
    {
        hover = i;
        setTooltip (i >= 0 ? String (finishFor (i).name) : String());
        setMouseCursor (i >= 0 ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
        repaint();
    }
}

void FinishSelector::mouseExit (const MouseEvent&)
{
    hover = -1;
    repaint();
}

//==============================================================================
InstructionsPanel::InstructionsPanel()
{
    close.getProperties().set ("noLed", true);
    close.onClick = [this] { setVisible (false); };
    addAndMakeVisible (close);
}

void InstructionsPanel::resized()
{
    close.setBounds (getWidth() - 116, getHeight() - 48, 96, 30);
}

void InstructionsPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff111318));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (Colour (0xff3a404a));
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

    r = r.reduced (28.0f, 22.0f);
    g.setColour (col::lcd);
    g.setFont (FontOptions (20.0f, Font::bold));
    g.drawText ("VoxAP quick instructions", r.removeFromTop (30.0f), Justification::centredLeft);
    r.removeFromTop (6.0f);

    const char* lines[] =
    {
        "1.  Put VoxAP on the vocal track, before any compressor.",
        "2.  TARGET sets the level the vocal should sit at (the pink line on the graph).",
        "3.  RANGE LOW / RANGE HIGH set how far it may turn the vocal down and up.",
        "4.  VOCAL SENS: turn it down if breaths, bleed or room noise get pushed up. The VOCAL lamp lights while it rides.",
        "5.  SPEED: fast catches single words, slow rides whole phrases.",
        "6.  MUSIC SENS needs a sidechain from your music bus: the vocal comes up when the music gets louder.",
        "7.  LIVE rides in real time.  WRITE also records the moves as Ride automation (set the track to Touch or Latch).",
        "\t READ plays that automation back; drag the fader to change it, double-click it for 0 dB.",
        "8.  LOOKAHEAD moves the fader before loud words arrive. It adds 10 ms of latency, which your DAW compensates.",
        "9.  FINISH (bottom left), a right-click on the faceplate or a click on the VOXAP logo changes the faceplate colour.",
        "10. Knobs: drag, double-click to reset, click the number to type.",
    };
    g.setFont (FontOptions (14.0f));
    for (auto* l : lines)
    {
        auto row = r.removeFromTop (31.0f);
        String text (l);
        if (text.startsWithChar ('\t'))          // continuation of the previous step
        {
            row.removeFromLeft (35.0f);
            text = text.substring (1).trim();
        }
        g.setColour (Colour (0xffd8dde6));
        g.drawFittedText (text, row.toNearestInt(), Justification::centredLeft, 2);
    }
    g.setColour (Colour (0xff8a93a1));
    g.setFont (FontOptions (13.0f));
    g.drawText ("The full user guide (VoxAP User Guide.pdf) is installed with the plug-in.",
                r.removeFromTop (30.0f), Justification::centredLeft);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& t)
    : attachment (s, id, slider)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 20);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    addAndMakeVisible (slider);

    title.setText (t.toUpperCase(), dontSendNotification);
    title.setJustificationType (Justification::centred);
    title.setFont (FontOptions (12.0f, Font::bold));
    title.getProperties().set ("engraved", true);
    addAndMakeVisible (title);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    title.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}
} // namespace vp

//==============================================================================
VoxAPEditor::Content::Content (VoxAPProcessor& p)
    : proc (p), fader (p),
      lookaheadAttachment (p.apvts, "lookahead", lookaheadButton)
{
    addAndMakeVisible (history);
    addAndMakeVisible (fader);

    const char* ids[]    = { "target", "rangeLow", "rangeHigh", "vocalSens", "musicSens", "speed", "output" };
    const char* titles[] = { "Target", "Range Low", "Range High", "Vocal Sens", "Music Sens", "Speed", "Output" };
    const Colour accents[] = { vp::col::target, vp::col::ride, vp::col::ride, vp::col::text, vp::col::out, vp::col::text, vp::col::text };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        knobs[i] = std::make_unique<vp::Knob> (p.apvts, ids[i], titles[i]);
        knobs[i]->slider.setColour (Slider::rotarySliderFillColourId, accents[i]);
        addAndMakeVisible (*knobs[i]);
    }
    knobs[0]->slider.setTooltip ("The level you want the vocal to sit at.");
    knobs[3]->slider.setTooltip ("How quiet a passage can be and still be ridden. Lower it if breaths, bleed or room noise get pushed up.");
    knobs[4]->slider.setTooltip ("Needs a sidechain from the music bus. Raises the vocal target when the music gets louder than usual.");
    knobs[5]->slider.setTooltip ("How fast the fader moves. Fast catches single words, slow rides whole phrases.");

    const char* modeNames[] = { "LIVE", "WRITE", "READ" };
    const Colour modeCols[] = { vp::col::ride, vp::col::write, vp::col::read };
    for (int i = 0; i < 3; ++i)
    {
        auto& b = modeButtons[(size_t) i];
        b.setButtonText (modeNames[i]);
        b.setColour (TextButton::buttonOnColourId, modeCols[i]);
        b.setClickingTogglesState (false);
        b.onClick = [this, i] { proc.setMode (i); };
        addAndMakeVisible (b);
    }
    modeButtons[0].setTooltip ("Rides the vocal in real time.");
    modeButtons[1].setTooltip ("Rides in real time and sends the moves to your DAW as Ride automation. Put the track in Touch or Latch automation.");
    modeButtons[2].setTooltip ("Plays back the Ride automation from your DAW. Drag the fader to edit by hand.");

    lookaheadButton.setTooltip ("Delays the audio by 10 ms so the fader moves before a loud word arrives. Adds 10 ms of latency (your DAW compensates).");
    addAndMakeVisible (lookaheadButton);

    finishSelector.onSelect = [this] (int i) { proc.setFinish (i); applyFinish (i); };
    addAndMakeVisible (finishSelector);

    helpButton.getProperties().set ("noLed", true);
    helpButton.setTooltip ("Quick instructions");
    helpButton.onClick = [this] { instructions.setVisible (true); instructions.toFront (false); };
    addAndMakeVisible (helpButton);

    addChildComponent (instructions);
}

void VoxAPEditor::Content::resized()
{
    const int w = kWidth;
    for (int i = 0; i < 3; ++i)
        modeButtons[(size_t) i].setBounds (w - 20 - (3 - i) * 84, 18, 78, 30);
    lookaheadButton.setBounds (w - 20 - 3 * 84 - 170, 18, 160, 30);

    history.setBounds (20, 66, w - 40 - 200, 330);
    fader.setBounds (w - 20 - 188, 66, 188, 330);

    auto row = Rectangle<int> (20, 420, w - 40, 140);
    const int kw = row.getWidth() / (int) knobs.size();
    for (auto& k : knobs)
        k->setBounds (row.removeFromLeft (kw).reduced (6, 0));

    // bottom strip: finish swatches (left) and instructions (right)
    finishSelector.setBounds (34, kHeight - 46, 430, 34);
    helpButton.setBounds (w - 34 - 150, kHeight - 44, 150, 30);

    instructions.setBounds (getLocalBounds().reduced (60, 50));
}

void VoxAPEditor::Content::applyFinish (int index)
{
    index = jlimit (0, vp::kNumFinishes - 1, index);
    if (index == finishIndex)
        return;

    finishIndex = index;
    if (auto* l = dynamic_cast<vp::LookAndFeel*> (&getLookAndFeel()))
        l->setFinish (index);
    faceplate = vp::makeBrushedMetal (kWidth * 2, kHeight * 2, vp::finishFor (index));
    finishSelector.setSelected (index);
    repaint();   // repaints every child, so the knobs' scales and labels pick up the new lettering colour
}

// Same finish choices as the swatches: right-click anywhere on the faceplate,
// or click the VOXAP logo.
void VoxAPEditor::Content::showFinishMenu()
{
    PopupMenu menu;
    menu.addSectionHeader ("Faceplate finish");
    for (int i = 0; i < vp::kNumFinishes; ++i)
        menu.addItem (i + 1, vp::finishFor (i).name, true, i == finishIndex);

    Component::SafePointer<Content> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withMousePosition(),
                        [safe] (int result)
                        {
                            if (safe != nullptr && result > 0)
                            {
                                safe->proc.setFinish (result - 1);
                                safe->applyFinish (result - 1);
                            }
                        });
}

void VoxAPEditor::Content::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu() || logoArea().contains (e.position))
        showFinishMenu();
}

void VoxAPEditor::Content::mouseMove (const MouseEvent& e)
{
    setMouseCursor (logoArea().contains (e.position) ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}

void VoxAPEditor::Content::drawLed (Graphics& g, Rectangle<float> r, Colour c, bool on, const String& label)
{
    vp::drawLedLamp (g, { r.getX() + 9.0f, r.getCentreY() }, 4.5f, c, on);
    vp::engrave (g, label, r.withTrimmedLeft (22.0f), Justification::centredLeft, FontOptions (11.5f, Font::bold),
                 vp::finishOf (*this));
}

void VoxAPEditor::Content::paint (Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    const auto& fin = vp::finishOf (*this);

    // brushed metal faceplate with bevelled edges
    g.drawImage (faceplate, area);
    g.setColour (Colours::white.withAlpha (0.5f));
    g.drawHorizontalLine (0, 0.0f, area.getWidth());
    g.drawVerticalLine (0, 0.0f, area.getHeight());
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawHorizontalLine ((int) area.getHeight() - 1, 0.0f, area.getWidth());
    g.drawVerticalLine ((int) area.getWidth() - 1, 0.0f, area.getHeight());

    vp::drawScrew (g, { 15.0f, 15.0f }, 6.5f, 0.6f);
    vp::drawScrew (g, { area.getWidth() - 15.0f, 15.0f }, 6.5f, 2.1f);
    vp::drawScrew (g, { 15.0f, area.getHeight() - 15.0f }, 6.5f, 1.3f);
    vp::drawScrew (g, { area.getWidth() - 15.0f, area.getHeight() - 15.0f }, 6.5f, 2.7f);

    // lettering
    vp::engrave (g, "VOXAP", { 26.0f, 14.0f, 160.0f, 36.0f }, Justification::centredLeft,
                 FontOptions (27.0f, Font::bold), fin);
    {
        // VOCAL AUTOPILOT  ·  [bear] HUMBLE BEXAR AUDIO: cream-outline bear on Gunmetal Blue and Polished Enamel Black
        const String prefix (CharPointer_UTF8 ("VOCAL AUTOPILOT  \xc2\xb7  "));
        const Font labelFont (FontOptions (12.0f, Font::bold));
        const Rectangle<float> labelArea { 136.0f, 14.0f, 340.0f, 36.0f };
        vp::engrave (g, prefix, labelArea, Justification::centredLeft, FontOptions (12.0f, Font::bold), fin);
        const bool darkFinish = String (fin.name) == "Gunmetal Blue" || String (fin.name) == "Polished Enamel Black";
        const auto brandArea = labelArea.withTrimmedLeft (GlyphArrangement::getStringWidth (labelFont, prefix));
        const auto textArea = bexar::drawBearBeforeLabel (g, "HUMBLE BEXAR AUDIO", labelFont, brandArea,
                                                          Justification::centredLeft, darkFinish);
        vp::engrave (g, "HUMBLE BEXAR AUDIO", textArea, Justification::centredLeft, FontOptions (12.0f, Font::bold), fin);
    }

    // windows for the graph and the fader
    vp::drawRecess (g, history.getBounds().toFloat(), 8.0f, fin);
    vp::drawRecess (g, fader.getBounds().toFloat(), 8.0f, fin);

    // status row
    auto status = Rectangle<float> (20.0f, 398.0f, (float) kWidth - 40.0f, 20.0f);
    drawLed (g, status.removeFromLeft (110.0f), vp::col::out, last.gate, "VOCAL");
    drawLed (g, status.removeFromLeft (170.0f), vp::col::read,
             sidechainConnected && musicActive, sidechainConnected ? "SIDECHAIN" : "NO SIDECHAIN");

    auto fmt = [] (float db) { return db <= voxap::kSilenceDb + 1.0f ? String ("-inf") : String (db, 1); };
    vp::engrave (g, "IN " + fmt (last.in) + "    TARGET " + String (last.target, 1) + "    OUT " + fmt (last.out) + "  dB",
                 status.removeFromRight (440.0f), Justification::centredRight, FontOptions (12.0f, Font::bold), fin);

    // a fine engraved rule above the bottom strip
    g.setColour (fin.text.withAlpha (0.35f));
    g.drawHorizontalLine (kHeight - 58, 30.0f, area.getWidth() - 30.0f);
    g.setColour (fin.shadow);
    g.drawHorizontalLine (kHeight - 57, 30.0f, area.getWidth() - 30.0f);
}

void VoxAPEditor::Content::refresh()
{
    applyFinish (proc.getFinish());   // follows session recall

    auto& m = proc.meters;
    last.in     = m.inDb.load();
    last.out    = m.outDb.load();
    last.ride   = m.rideDb.load();
    last.target = m.targetDb.load();
    last.gate   = m.gate.load();
    sidechainConnected = m.sidechainConnected.load();
    musicActive        = m.music.load();

    const float lo = proc.apvts.getRawParameterValue ("rangeLow")->load();
    const float hi = proc.apvts.getRawParameterValue ("rangeHigh")->load();
    const int mode = proc.getMode();

    history.push (last, lo, hi);
    fader.update (last.ride, lo, hi, mode);
    for (int i = 0; i < 3; ++i)
        modeButtons[(size_t) i].setToggleState (i == mode, dontSendNotification);

    repaint (0, 396, kWidth, 24);
}

//==============================================================================
VoxAPEditor::VoxAPEditor (VoxAPProcessor& p)
    : AudioProcessorEditor (&p), proc (p), content (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    content.setBounds (0, 0, kWidth, kHeight);
    content.applyFinish (p.getFinish());

    setResizable (true, true);
    setResizeLimits (kWidth / 2, kHeight / 2, kWidth * 2, kHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) kWidth / (double) kHeight);
    setSize (kWidth, kHeight);

    startTimerHz (30);
}

VoxAPEditor::~VoxAPEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxAPEditor::paint (Graphics& g)
{
    g.fillAll (vp::col::bg);
}

void VoxAPEditor::resized()
{
    const float scale = (float) getWidth() / (float) kWidth;
    content.setTransform (AffineTransform::scale (scale));
}

void VoxAPEditor::timerCallback()
{
    content.refresh();
}
