#include "PluginEditor.h"
#include <complex>

using namespace nwp;

namespace
{
constexpr int editorW = 940;
constexpr int editorH = 620;

juce::Path mountainRange (const std::vector<juce::Point<float>>& pts, float bottom)
{
    juce::Path p;
    p.startNewSubPath (pts.front().x, bottom);
    for (auto& pt : pts) p.lineTo (pt);
    p.lineTo (pts.back().x, bottom);
    p.closeSubPath();
    return p;
}

void drawPineSilhouette (juce::Graphics& g, float x, float baseY, float h)
{
    juce::Path p;
    const int tiers = 4;
    for (int i = 0; i < tiers; ++i)
    {
        const float hb = 0.12f + 0.2f * (float) i;
        const float ht = hb + 0.34f;
        const float w  = h * 0.22f * (1.0f - 0.18f * (float) i);
        p.addTriangle (x - w, baseY - h * hb, x + w, baseY - h * hb, x, baseY - h * juce::jmin (1.0f, ht));
    }
    p.addRectangle (x - h * 0.025f, baseY - h * 0.14f, h * 0.05f, h * 0.14f);
    g.fillPath (p);
}

void drawScrew (juce::Graphics& g, float cx, float cy)
{
    auto r = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ cx, cy });
    juce::ColourGradient cg (colors::silverLight, r.getX(), r.getY(), colors::silverDark, r.getRight(), r.getBottom(), false);
    g.setGradientFill (cg);
    g.fillEllipse (r);
    g.setColour (juce::Colour (0x80000000));
    g.drawLine (cx - 3.0f, cy - 3.0f, cx + 3.0f, cy + 3.0f, 1.2f);
}

// Same per-mode stage spread as the processor, used for the LCD response curve.
constexpr float spreadForMode[numModes] { 0.0f, 0.0f, 0.25f, 1.2f, 0.0f, 0.0f, 0.0f };
} // namespace

//==============================================================================
// Background
//==============================================================================
void Background::paint (juce::Graphics& g)
{
    using namespace colors;
    const float w = (float) getWidth();
    const float sh = (float) sceneHeight;

    // ---- sky --------------------------------------------------------------
    juce::ColourGradient sky (skyTop, 0, 0, skyHorizon, 0, sh * 0.78f, false);
    sky.addColour (0.55, skyMid);
    g.setGradientFill (sky);
    g.fillRect (0.0f, 0.0f, w, sh);

    // stars (deterministic)
    juce::Random r (4242);
    for (int i = 0; i < 90; ++i)
    {
        const float x = r.nextFloat() * w, y = r.nextFloat() * sh * 0.55f;
        const float s = 0.6f + r.nextFloat() * 1.3f;
        g.setColour (juce::Colours::white.withAlpha (0.25f + 0.55f * r.nextFloat() * (1.0f - y / (sh * 0.55f))));
        g.fillEllipse (x, y, s, s);
    }

    // faint aurora ribbons
    for (int band = 0; band < 2; ++band)
    {
        juce::Path a;
        const float baseY = 48.0f + band * 16.0f;
        a.startNewSubPath (0.0f, baseY);
        for (float x = 0.0f; x <= w; x += 20.0f)
            a.lineTo (x, baseY + 14.0f * std::sin (x * 0.008f + band * 1.7f) + 6.0f * std::sin (x * 0.021f));
        g.setColour (juce::Colour (band == 0 ? 0xff8fe3d9 : 0xffa6dcff).withAlpha (0.10f));
        g.strokePath (a, juce::PathStrokeType (16.0f, juce::PathStrokeType::curved));
        g.setColour (juce::Colour (band == 0 ? 0xff8fe3d9 : 0xffa6dcff).withAlpha (0.06f));
        g.strokePath (a, juce::PathStrokeType (34.0f, juce::PathStrokeType::curved));
    }

    // ---- mountains ---------------------------------------------------------
    auto far = mountainRange ({ { 0, 128 }, { 60, 104 }, { 120, 116 }, { 205, 72 }, { 260, 96 }, { 330, 84 }, { 420, 112 },
                                { 500, 64 }, { 560, 90 }, { 640, 78 }, { 720, 108 }, { 800, 70 }, { 870, 98 }, { 940, 86 } }, sh);
    g.setColour (mountainFar);
    g.fillPath (far);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (far);
        juce::Path snowLine;
        snowLine.startNewSubPath (0, 0);
        for (float x = 0; x <= w; x += 14.0f)
            snowLine.lineTo (x, 92.0f + 7.0f * std::sin (x * 0.11f) + 4.0f * std::sin (x * 0.31f));
        snowLine.lineTo (w, 0);
        snowLine.closeSubPath();
        juce::ColourGradient sg (snow, 0, 60, snow.withAlpha (0.55f), 0, 100, false);
        g.setGradientFill (sg);
        g.fillPath (snowLine);
    }

    auto mid = mountainRange ({ { 0, 150 }, { 90, 122 }, { 170, 146 }, { 260, 118 }, { 350, 150 }, { 450, 126 }, { 540, 152 },
                                { 610, 120 }, { 700, 146 }, { 780, 128 }, { 860, 150 }, { 940, 132 } }, sh);
    g.setColour (mountainMid);
    g.fillPath (mid);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (mid);
        juce::Path snowLine;
        snowLine.startNewSubPath (0, 0);
        for (float x = 0; x <= w; x += 12.0f)
            snowLine.lineTo (x, 128.0f + 5.0f * std::sin (x * 0.13f + 1.0f));
        snowLine.lineTo (w, 0);
        snowLine.closeSubPath();
        g.setColour (snow.withAlpha (0.35f));
        g.fillPath (snowLine);
    }

    // horizon haze
    juce::ColourGradient haze (skyHorizon.withAlpha (0.0f), 0, 120, skyHorizon.withAlpha (0.35f), 0, sh, false);
    g.setGradientFill (haze);
    g.fillRect (0.0f, 120.0f, w, sh - 120.0f);

    // distant pine line
    g.setColour (pineDark.withAlpha (0.85f));
    juce::Random pr (777);
    for (float x = -4.0f; x < w; x += 7.0f + pr.nextFloat() * 9.0f)
    {
        const float ridge = 182.0f + 6.0f * std::sin (x * 0.017f) + 4.0f * std::sin (x * 0.05f);
        drawPineSilhouette (g, x, ridge + 6.0f, 18.0f + pr.nextFloat() * 26.0f);
    }

    // snowy foreground knoll for the hero tree
    juce::Path knoll;
    knoll.startNewSubPath (640, sh);
    knoll.cubicTo (720, 196, 760, 190, 830, 192);
    knoll.cubicTo (880, 193, 920, 198, w, 200);
    knoll.lineTo (w, sh);
    knoll.closeSubPath();
    juce::ColourGradient kg (snow, 830, 190, juce::Colour (0xff9db7cc), 830, sh, false);
    g.setGradientFill (kg);
    g.fillPath (knoll);

    // ---- title -------------------------------------------------------------
    {
        auto titleFont = uiFont (40.0f, true, 0.16f);
        g.setFont (titleFont);
        juce::ColourGradient tg (juce::Colours::white, 0, 22, silver, 0, 64, false);
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawText ("NORTH WIND", 32, 26, 520, 44, juce::Justification::left, false);
        g.setGradientFill (tg);
        g.drawText ("NORTH WIND", 30, 24, 520, 44, juce::Justification::left, false);

        g.setFont (uiFont (15.0f, true, 0.62f));
        g.setColour (iceBlue);
        g.drawText ("PHASER", 33, 68, 300, 20, juce::Justification::left, false);
        g.setFont (uiFont (10.5f, true, 0.2f));
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawText ("4 - 24 STAGE  /  FEEDBACK  /  ENVELOPE  /  STEP", 34, 91, 400, 14, juce::Justification::left, false);
        g.setColour (labelText.withAlpha (0.9f));
        g.drawText ("4 - 24 STAGE  /  FEEDBACK  /  ENVELOPE  /  STEP", 33, 90, 400, 14, juce::Justification::left, false);
    }

    // ---- control panel ------------------------------------------------------
    auto panel = juce::Rectangle<float> (0.0f, sh, w, (float) getHeight() - sh);
    juce::ColourGradient pg (panelTop, 0, sh, panelBottom, 0, (float) getHeight(), false);
    g.setGradientFill (pg);
    g.fillRect (panel);

    juce::Random br (99);   // brushed metal grain
    for (float y = sh + 2.0f; y < (float) getHeight(); y += 2.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.008f + 0.012f * br.nextFloat()));
        g.drawHorizontalLine ((int) y, 0.0f, w);
    }

    g.setColour (silver.withAlpha (0.55f));
    g.drawHorizontalLine ((int) sh, 0.0f, w);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawHorizontalLine ((int) sh + 1, 0.0f, w);

    auto section = [&g] (juce::Rectangle<int> rr)
    {
        auto f = rr.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRoundedRectangle (f, 8.0f);
        g.setColour (colors::silver.withAlpha (0.16f));
        g.drawRoundedRectangle (f.reduced (0.5f), 8.0f, 1.0f);
    };
    section (phaserArea);
    section (windArea);

    // divider in phaser section
    g.setColour (silver.withAlpha (0.12f));
    g.drawHorizontalLine (526, (float) phaserArea.getX() + 12.0f, (float) phaserArea.getRight() - 12.0f);

    for (auto& l : labels)
    {
        g.setColour (labelText);
        g.setFont (uiFont (l.size, true, 0.12f));
        g.drawFittedText (l.text, l.area, juce::Justification::centred, 1, 0.8f);
    }

    drawScrew (g, 7.0f, sh + 8.0f);
    drawScrew (g, w - 7.0f, sh + 8.0f);
    drawScrew (g, 7.0f, (float) getHeight() - 8.0f);
    drawScrew (g, w - 7.0f, (float) getHeight() - 8.0f);
}

//==============================================================================
// WindScene
//==============================================================================
WindScene::WindScene()
{
    setInterceptsMouseClicks (false, false);
    for (int i = 0; i < 46; ++i)
        particles.push_back ({ rng.nextFloat() * (float) editorW, rng.nextFloat() * (float) Background::sceneHeight,
                               0.5f + rng.nextFloat(), 0.0f, 0.25f + 0.55f * rng.nextFloat(), rng.nextFloat() * 6.28f });
}

void WindScene::advance (float dt, float sweep, float amount, float motion, float wind, float gust)
{
    dt = juce::jlimit (0.0f, 0.1f, dt);
    time += dt;

    // overall wind strength driven by the effect and the noise generator
    const float target = juce::jlimit (0.0f, 1.2f, motion * 0.9f + wind * 1.2f);
    windStrength += (target - windStrength) * (1.0f - std::exp (-dt / 0.45f));

    flutter = 0.5f * std::sin (time * 7.3f) + 0.3f * std::sin (time * 11.9f + 1.3f) + 0.2f * std::sin (time * 3.1f);

    const float bendTarget = windStrength * 0.30f
                           + (sweep - 0.5f) * 2.0f * amount * 0.20f
                           + flutter * 0.05f * windStrength
                           + (gust - 0.5f) * wind * 0.25f;

    // critically-ish damped spring so the tree feels like it has mass
    const float k = 55.0f, c = 7.5f;
    bendVel += (k * (bendTarget - bend) - c * bendVel) * dt;
    bend += bendVel * dt;
    bend = juce::jlimit (-0.6f, 0.75f, bend);

    const float w = (float) getWidth(), h = (float) getHeight();
    for (auto& p : particles)
    {
        const float vx = 8.0f + windStrength * 420.0f * p.speed;
        const float vy = 16.0f * (1.0f - juce::jmin (1.0f, windStrength)) * p.speed + 6.0f * std::sin (time * 1.7f + p.phase);
        p.x += vx * dt;
        p.y += vy * dt;
        p.len = 1.5f + vx * 0.05f;
        if (p.x - p.len > w) { p.x = -rng.nextFloat() * 40.0f; p.y = rng.nextFloat() * h; }
        if (p.y > h)         { p.y = 0.0f; p.x = rng.nextFloat() * w; }
    }

    repaint();
}

juce::Path WindScene::makeTree (float baseX, float baseY, float height, float b, juce::Path& rim, juce::Path& snowOut) const
{
    juce::Path p;
    auto offset = [&] (float h) { return b * height * 0.75f * h * h; };
    auto slope  = [&] (float h) { return b * 0.75f * 2.0f * h; };   // d(offset)/d(height)

    // trunk
    const float tw = height * 0.045f;
    p.startNewSubPath (baseX - tw, baseY);
    p.lineTo (baseX + tw, baseY);
    p.lineTo (baseX + offset (0.25f) + tw * 0.8f, baseY - height * 0.25f);
    p.lineTo (baseX + offset (0.25f) - tw * 0.8f, baseY - height * 0.25f);
    p.closeSubPath();

    const int tiers = 6;
    for (int i = 0; i < tiers; ++i)
    {
        const float hb = 0.14f + 0.135f * (float) i;
        const float ht = juce::jmin (1.0f, hb + 0.27f);
        const float half = height * 0.30f * (1.0f - 0.145f * (float) i);
        const float tilt = std::atan (slope (hb));
        const float cs = std::cos (tilt), sn = std::sin (tilt);

        const juce::Point<float> c  (baseX + offset (hb), baseY - height * hb);
        const juce::Point<float> tip (baseX + offset (ht) + b * height * 0.04f * (float) i, baseY - height * ht);

        // branches droop at the ends and get pushed downwind
        const float droop = half * 0.2f;
        const juce::Point<float> left  (c.x - half * cs + b * half * 0.25f, c.y - half * sn + droop);
        const juce::Point<float> right (c.x + half * cs + b * half * 0.15f, c.y + half * sn + droop);

        juce::Path tier;
        tier.startNewSubPath (tip);
        tier.lineTo (tip + (left - tip) * 0.55f + juce::Point<float> (half * 0.10f, 0.0f));
        tier.lineTo (tip + (left - tip) * 0.62f - juce::Point<float> (half * 0.08f, -half * 0.02f));
        tier.lineTo (left);
        tier.quadraticTo ({ c.x, c.y + droop * 0.6f }, right);
        tier.lineTo (tip + (right - tip) * 0.62f + juce::Point<float> (half * 0.08f, half * 0.02f));
        tier.lineTo (tip + (right - tip) * 0.55f - juce::Point<float> (half * 0.10f, 0.0f));
        tier.closeSubPath();
        p.addPath (tier);

        // moonlight catches the upwind (left) edge of each tier
        // (upper part of lower tiers is hidden behind the tier above)
        if (i == tiers - 1)
        {
            rim.startNewSubPath (tip);
            rim.lineTo (tip + (left - tip) * 0.55f + juce::Point<float> (half * 0.10f, 0.0f));
        }
        // snow lying along the upwind half of each branch tier
        snowOut.startNewSubPath (left + juce::Point<float> (half * 0.06f, -1.5f));
        snowOut.quadraticTo ({ left.x + half * 0.35f, c.y + droop * 0.55f - 1.2f }, { left.x + half * 0.75f, c.y + droop * 0.4f - 1.0f });

        rim.startNewSubPath (tip + (left - tip) * 0.62f - juce::Point<float> (half * 0.08f, -half * 0.02f));
        rim.lineTo (left);
    }
    return p;
}

void WindScene::paint (juce::Graphics& g)
{
    using namespace colors;

    // wind streaks / snow
    for (auto& p : particles)
    {
        const float a = p.alpha * (0.45f + 0.55f * juce::jmin (1.0f, windStrength + 0.25f));
        g.setColour (juce::Colours::white.withAlpha (a));
        if (p.len < 3.0f)
            g.fillEllipse (p.x, p.y, 2.0f, 2.0f);
        else
            g.drawLine (p.x - p.len, p.y, p.x, p.y, 1.1f);
    }

    // hero pine
    const float baseX = 830.0f, baseY = 194.0f, height = 112.0f;
    juce::Path rim, snowPath;
    auto tree = makeTree (baseX, baseY, height, bend, rim, snowPath);

    g.setColour (juce::Colours::black.withAlpha (0.25f));   // soft shadow on snow
    g.fillEllipse (baseX - 34.0f + bend * 20.0f, baseY - 3.0f, 70.0f, 8.0f);

    juce::ColourGradient tg (juce::Colour (0xff2c5446), baseX - 30.0f, baseY - height, juce::Colour (0xff0f2421), baseX + 30.0f, baseY, false);
    g.setGradientFill (tg);
    g.fillPath (tree);

    g.setColour (iceBlue.withAlpha (0.55f));   // moonlit rim
    g.strokePath (rim, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // snow resting on the branches
    g.setColour (snow.withAlpha (0.92f));
    g.strokePath (snowPath, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
// LcdDisplay
//==============================================================================
void LcdDisplay::paint (juce::Graphics& g)
{
    using namespace colors;
    auto r = getLocalBounds().toFloat();

    // bezel
    g.setColour (juce::Colour (0xff070b10));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (silver.withAlpha (0.35f));
    g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f);

    auto screen = r.reduced (6.0f);
    juce::ColourGradient bl (lcdLight, screen.getX(), screen.getY(), lcdDark, screen.getX(), screen.getBottom(), false);
    g.setGradientFill (bl);
    g.fillRoundedRectangle (screen, 4.0f);

    // scanlines
    g.setColour (lcdInk.withAlpha (0.035f));
    for (float y = screen.getY(); y < screen.getBottom(); y += 3.0f)
        g.drawHorizontalLine ((int) y, screen.getX(), screen.getRight());

    auto content = screen.reduced (10.0f, 6.0f);
    auto text = content.removeFromLeft (content.getWidth() * 0.48f);
    content.removeFromLeft (8.0f);

    const auto ink = lcdInk;
    g.setColour (ink);
    g.setFont (lcdFont (20.0f, true));
    g.drawText (modeNames()[state.mode], text.removeFromTop (24.0f), juce::Justification::left, false);

    g.setFont (lcdFont (11.5f));
    g.setColour (ink.withAlpha (0.75f));
    g.drawText (modeTaglines()[state.mode] + "  /  " + juce::String (state.stages) + " st", text.removeFromTop (16.0f),
                juce::Justification::left, false);

    g.setColour (ink);
    juce::String rateLine;
    if (state.mode == envelopeMode)
        rateLine = "ENV  driven by input";
    else if (state.sync)
        rateLine = "SYNC " + state.division + (state.mode == stepMode ? "/step" : "") + "  " + juce::String (juce::roundToInt (state.bpm)) + "bpm";
    else
        rateLine = "RATE " + juce::String (state.rateHz, state.rateHz < 1.0f ? 2 : 1) + " Hz";
    g.drawText (rateLine, text.removeFromTop (16.0f), juce::Justification::left, false);

    g.drawText ("FB " + juce::String (state.effFeedback >= 0 ? "+" : "") + juce::String (juce::roundToInt (state.effFeedback * 100.0f))
                + "%   MIX " + juce::String (juce::roundToInt (state.mix * 100.0f)) + "%",
                text.removeFromTop (16.0f), juce::Justification::left, false);

    // focus line (last touched control, else the wind status)
    auto focus = text.removeFromBottom (18.0f);
    g.setColour (ink.withAlpha (0.12f));
    g.fillRect (focus.withTrimmedRight (4.0f));
    g.setColour (ink);
    g.setFont (lcdFont (12.0f, true));
    if (state.focusName.isNotEmpty())
    {
        g.drawText ("> " + state.focusName, focus.reduced (4.0f, 0.0f), juce::Justification::left, false);
        g.drawText (state.focusValue, focus.reduced (8.0f, 0.0f), juce::Justification::right, false);
    }
    else
    {
        g.drawText (state.windText, focus.reduced (4.0f, 0.0f), juce::Justification::left, false);
    }

    // ---- live response curve --------------------------------------------------
    auto graph = content;
    if (state.mode == stepMode)
    {
        auto dots = graph.removeFromBottom (12.0f);
        const float dw = dots.getWidth() / (float) state.numSteps;
        for (int i = 0; i < state.numSteps; ++i)
        {
            auto d = juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ dots.getX() + dw * ((float) i + 0.5f), dots.getCentreY() });
            g.setColour (ink.withAlpha (i == state.step ? 1.0f : 0.25f));
            g.fillEllipse (d);
        }
        graph.removeFromBottom (2.0f);
    }

    g.setColour (ink.withAlpha (0.35f));
    g.drawRect (graph, 1.0f);

    const float fs = 48000.0f;
    auto xForFreq = [&] (float f) { return graph.getX() + graph.getWidth() * (std::log10 (f / 20.0f) / 3.0f); };
    g.setColour (ink.withAlpha (0.15f));
    for (float f : { 100.0f, 1000.0f, 10000.0f })
        g.drawVerticalLine ((int) xForFreq (f), graph.getY(), graph.getBottom());
    const float dbTop = 12.0f, dbBottom = -30.0f;
    auto yForDb = [&] (float db) { return juce::jmap (juce::jlimit (dbBottom, dbTop, db), dbTop, dbBottom, graph.getY() + 2.0f, graph.getBottom() - 2.0f); };
    g.drawHorizontalLine ((int) yForDb (0.0f), graph.getX(), graph.getRight());

    // coefficients for the current sweep position
    const int n = juce::jlimit (1, maxStages, state.stages);
    float coefs[maxStages];
    const float spread = spreadForMode[juce::jlimit (0, (int) numModes - 1, state.mode)];
    for (int s = 0; s < n; ++s)
    {
        const float offs = n > 1 ? spread * ((float) s / (float) (n - 1) - 0.5f) : 0.0f;
        coefs[s] = allpassCoef (juce::jlimit (20.0f, fs * 0.45f, state.cornerHz * std::exp2 (offs)), fs);
    }

    const float fb = state.effFeedback;
    const float wetComp = state.mode == feedbackMode ? 1.0f - 0.45f * std::abs (fb) : 1.0f;
    juce::Path curve;
    const int points = juce::jmax (32, (int) graph.getWidth() / 2);
    for (int i = 0; i <= points; ++i)
    {
        const float f = 20.0f * std::pow (1000.0f, (float) i / (float) points);
        const float w = juce::MathConstants<float>::twoPi * f / fs;
        const std::complex<float> zInv = std::polar (1.0f, -w);
        std::complex<float> a (1.0f, 0.0f);
        for (int s = 0; s < n; ++s)
            a *= (coefs[s] + zInv) / (1.0f + coefs[s] * zInv);
        const auto wet = a / (1.0f - fb * a) * wetComp;
        const auto h = (1.0f - state.mix) + state.mix * wet;
        const float db = juce::Decibels::gainToDecibels (std::abs (h), -60.0f);
        const float x = graph.getX() + graph.getWidth() * (float) i / (float) points;
        if (i == 0) curve.startNewSubPath (x, yForDb (db));
        else        curve.lineTo (x, yForDb (db));
    }

    juce::Path fill (curve);
    fill.lineTo (graph.getRight(), graph.getBottom());
    fill.lineTo (graph.getX(), graph.getBottom());
    fill.closeSubPath();
    g.setColour (ink.withAlpha (0.12f));
    g.fillPath (fill);
    g.setColour (ink);
    g.strokePath (curve, juce::PathStrokeType (1.6f));

    // sweep marker
    const float mx = xForFreq (juce::jlimit (20.0f, 20000.0f, state.cornerHz));
    g.setColour (ink.withAlpha (0.45f));
    for (float y = graph.getY() + 2.0f; y < graph.getBottom(); y += 6.0f)
        g.drawVerticalLine ((int) mx, y, juce::jmin (graph.getBottom(), y + 3.0f));
}

//==============================================================================
// PresetDisplay
//==============================================================================
void PresetDisplay::setText (const juce::String& name, bool modified, bool open)
{
    if (name == text && modified == isModified && open == isOpen)
        return;
    text = name; isModified = modified; isOpen = open;
    repaint();
}

void PresetDisplay::paint (juce::Graphics& g)
{
    using namespace colors;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff070b10));
    g.fillRoundedRectangle (r, 4.0f);
    auto screen = r.reduced (2.5f);
    juce::ColourGradient bl (lcdLight, screen.getX(), screen.getY(), lcdDark, screen.getX(), screen.getBottom(), false);
    g.setGradientFill (bl);
    g.fillRoundedRectangle (screen, 2.5f);
    g.setColour ((isMouseOver() || isOpen) ? iceBlue : silver.withAlpha (0.4f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    auto content = screen.reduced (8.0f, 0.0f);
    // open/close arrow
    auto arrowArea = content.removeFromRight (12.0f);
    juce::Path arrow;
    const float cx = arrowArea.getCentreX(), cy = arrowArea.getCentreY();
    if (isOpen) arrow.addTriangle (cx - 4.0f, cy + 2.5f, cx + 4.0f, cy + 2.5f, cx, cy - 2.5f);
    else        arrow.addTriangle (cx - 4.0f, cy - 2.5f, cx + 4.0f, cy - 2.5f, cx, cy + 2.5f);
    g.setColour (lcdInk.withAlpha (0.8f));
    g.fillPath (arrow);

    g.setColour (lcdInk);
    g.setFont (lcdFont (13.0f, true));
    g.drawFittedText (text + (isModified ? " *" : ""), content.toNearestInt(), juce::Justification::centredLeft, 1, 0.8f);
}

//==============================================================================
// PresetBrowser
//==============================================================================
PresetBrowser::PresetBrowser()
{
    list.setModel (this);
    list.setRowHeight (20);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    list.getVerticalScrollBar().setColour (juce::ScrollBar::thumbColourId, colors::iceBlueDim);
    addAndMakeVisible (list);
}

void PresetBrowser::setEntries (std::vector<Entry> e, int selectedIndex)
{
    entries = std::move (e);
    selected = selectedIndex;
    list.updateContent();
    list.repaint();
    for (int row = 0; row < (int) entries.size(); ++row)
        if (! entries[(size_t) row].header && entries[(size_t) row].index == selected)
            list.scrollToEnsureRowIsOnscreen (row);
}

void PresetBrowser::paint (juce::Graphics& g)
{
    using namespace colors;
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 6.0f);
    juce::ColourGradient bg (juce::Colour (0xff17212d), 0, 0, juce::Colour (0xff0d141c), 0, r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (iceBlue.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void PresetBrowser::resized() { list.setBounds (getLocalBounds().reduced (6)); }

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    using namespace colors;
    if (! juce::isPositiveAndBelow (row, (int) entries.size()))
        return;
    const auto& e = entries[(size_t) row];
    if (e.header)
    {
        g.setColour (iceBlue.withAlpha (e.index == -1 ? 0.9f : 0.5f));
        g.setFont (uiFont (e.index == -1 ? 10.5f : 11.0f, e.index == -1, 0.12f));
        g.drawText (e.text, 6, 0, w - 12, h, juce::Justification::bottomLeft, true);
        return;
    }
    const bool isSel = e.index == selected;
    if (isSel)
    {
        g.setColour (iceBlue.withAlpha (0.22f));
        g.fillRoundedRectangle (1.0f, 1.0f, (float) w - 2.0f, (float) h - 2.0f, 3.0f);
    }
    g.setColour (isSel ? silverLight : labelText);
    g.setFont (uiFont (12.5f, isSel));
    g.drawText (e.text, 14, 0, w - 20, h, juce::Justification::centredLeft, true);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, (int) entries.size()) && ! entries[(size_t) row].header && onSelect)
        onSelect (entries[(size_t) row].index);
}

//==============================================================================
// LedStrip
//==============================================================================
void LedStrip::setLevels (const std::array<float, 6>& v)
{
    bool changed = false;
    for (size_t i = 0; i < v.size(); ++i)
        if (std::abs (v[i] - levels[i]) > 0.01f) { changed = true; break; }
    if (changed) { levels = v; repaint(); }
}

void LedStrip::paint (juce::Graphics& g)
{
    using namespace colors;
    static constexpr const char* names[6] { "LFO", "ENV", "STEP", "SYNC", "WIND", "PEAK" };
    const float rowH = (float) getHeight() / 6.0f;
    g.setFont (uiFont (10.5f, true, 0.12f));
    for (int i = 0; i < 6; ++i)
    {
        const float cy = rowH * ((float) i + 0.5f);
        const float v = juce::jlimit (0.0f, 1.0f, levels[(size_t) i]);
        auto led = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ 14.0f, cy });
        const auto onCol = (i == 5) ? juce::Colour (0xffeef8ff) : iceBlue;

        g.setColour (juce::Colour (0xff060a0e));
        g.fillEllipse (led.expanded (1.5f));
        if (v > 0.02f)
        {
            g.setColour (onCol.withAlpha (0.28f * v));
            g.fillEllipse (led.expanded (5.0f));
        }
        g.setColour (juce::Colour (0xff1c2c3b).interpolatedWith (onCol, v));
        g.fillEllipse (led);
        g.setColour (juce::Colours::white.withAlpha (0.25f + 0.5f * v));
        g.fillEllipse (led.getX() + 2.5f, led.getY() + 2.0f, 3.0f, 2.5f);

        g.setColour (labelText.withAlpha (0.55f + 0.45f * v));
        g.drawText (names[i], juce::Rectangle<float> (28.0f, cy - 8.0f, (float) getWidth() - 28.0f, 16.0f), juce::Justification::left, false);
    }
}

//==============================================================================
// Editor
//==============================================================================
NorthWindPhaserEditor::NorthWindPhaserEditor (NorthWindPhaserProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);

    addAndMakeVisible (background);
    addAndMakeVisible (scene);
    addAndMakeVisible (lcd);
    addAndMakeVisible (leds);

    setupKnob (intensity, ID::intensity, true);
    setupKnob (rate, ID::rate);
    setupKnob (depth, ID::depth);
    setupKnob (centre, ID::centre);
    setupKnob (feedback, ID::feedback);
    setupKnob (stereo, ID::stereo);
    setupKnob (envSens, ID::envSens);
    setupKnob (envSpeed, ID::envSpeed);
    setupKnob (steps, ID::steps);
    setupKnob (glide, ID::glide);
    setupKnob (gust, ID::noiseGust);
    setupKnob (follow, ID::noiseFollow);
    setupFader (windLevel, ID::noiseLevel);
    setupFader (mix, ID::mix);
    setupFader (output, ID::output);

    setupChoiceButtons (modeButtons, modeNames(), 1001, ID::mode, modeAttachment);
    setupChoiceButtons (densityButtons, densityNames(), 1002, ID::density, densityAttachment);
    setupChoiceButtons (colorButtons, { "WHITE", "PINK", "BROWN" }, 1003, ID::noiseColor, colorAttachment);

    for (auto* b : { &syncButton, &preButton })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ID::sync, syncButton);
    preAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, ID::noisePre, preButton);

    // Division stepper (no popup menus anywhere in this UI)
    divisionLabel.setJustificationType (juce::Justification::centred);
    divisionLabel.setFont (lcdFont (13.0f, true));
    divisionLabel.setColour (juce::Label::backgroundColourId, colors::lcdDark);
    divisionLabel.setColour (juce::Label::textColourId, colors::lcdInk);
    divisionLabel.setColour (juce::Label::outlineColourId, juce::Colours::black);
    addAndMakeVisible (divisionLabel);
    addAndMakeVisible (divDown);
    addAndMakeVisible (divUp);

    auto* divParam = proc.apvts.getParameter (ID::division);
    divisionAttachment = std::make_unique<juce::ParameterAttachment> (*divParam,
        [this] (float v) { divisionLabel.setText (divisionNames()[juce::roundToInt (v)], juce::dontSendNotification); }, nullptr);
    divisionAttachment->sendInitialUpdate();

    auto stepDivision = [this, divParam] (int delta)
    {
        const int current = juce::roundToInt (divParam->convertFrom0to1 (divParam->getValue()));
        const int next = juce::jlimit (0, divisionNames().size() - 1, current + delta);
        if (next != current && divisionAttachment != nullptr)
            divisionAttachment->setValueAsCompleteGesture ((float) next);
    };
    divDown.onClick = [stepDivision] { stepDivision (-1); };
    divUp.onClick   = [stepDivision] { stepDivision (1); };

    // ---- preset bar ----------------------------------------------------------
    presetDisplay.setComponentID ("presetDisplay");
    addAndMakeVisible (presetDisplay);
    for (auto* b : { &presetPrev, &presetNext, &presetSave, &presetDelete })
        addAndMakeVisible (*b);
    presetDisplay.onClick = [this] { showBrowser (! presetBrowser.isVisible()); };
    presetPrev.onClick    = [this] { stepPreset (-1); };
    presetNext.onClick    = [this] { stepPreset (1); };
    presetSave.onClick    = [this] { if (saving) finishSave (true); else beginSave(); };
    presetDelete.onClick  = [this]
    {
        if (saving) { finishSave (false); return; }
        const int idx = proc.getCurrentPresetIndex();
        if (! proc.isUserPreset (idx)) return;
        if (deleteArmTicks == 0) { deleteArmTicks = 90; presetDelete.setButtonText ("SURE?"); return; }   // click again within 3 s
        deleteArmTicks = 0;
        presetDelete.setButtonText ("DELETE");
        proc.deleteUserPreset (idx);
        updatePresetBar (true);
    };

    presetNameEditor.setFont (lcdFont (13.0f, true));
    presetNameEditor.setJustification (juce::Justification::centredLeft);
    presetNameEditor.setIndents (8, 4);
    presetNameEditor.setInputRestrictions (40);
    presetNameEditor.setTextToShowWhenEmpty ("Name your preset", colors::lcdInk.withAlpha (0.45f));
    presetNameEditor.setColour (juce::TextEditor::backgroundColourId, colors::lcdLight);
    presetNameEditor.setColour (juce::TextEditor::textColourId, colors::lcdInk);
    presetNameEditor.setColour (juce::TextEditor::highlightColourId, colors::iceBlueDim.withAlpha (0.5f));
    presetNameEditor.setColour (juce::TextEditor::highlightedTextColourId, colors::lcdInk);
    presetNameEditor.setColour (juce::CaretComponent::caretColourId, colors::lcdInk);
    presetNameEditor.setColour (juce::TextEditor::outlineColourId, colors::iceBlue);
    presetNameEditor.setColour (juce::TextEditor::focusedOutlineColourId, colors::iceBlue);
    presetNameEditor.onReturnKey = [this] { finishSave (true); };
    presetNameEditor.onEscapeKey = [this] { finishSave (false); };
    addChildComponent (presetNameEditor);

    browserBackdrop.onClick = [this] { showBrowser (false); };
    presetBrowser.onSelect  = [this] (int index) { proc.selectPreset (index); showBrowser (false); updatePresetBar (true); };
    addChildComponent (browserBackdrop);
    addChildComponent (presetBrowser);

    namedSliders = { { &intensity, "INTENSITY" }, { &rate, "RATE" }, { &depth, "DEPTH" }, { &centre, "CENTRE" },
                     { &feedback, "FEEDBACK" }, { &stereo, "STEREO" }, { &envSens, "ENV SENS" }, { &envSpeed, "ENV SPEED" },
                     { &steps, "STEPS" }, { &glide, "GLIDE" }, { &gust, "GUST" }, { &follow, "FOLLOW" },
                     { &windLevel, "WIND LEVEL" }, { &mix, "MIX" }, { &output, "OUTPUT" } };

    setSize (editorW, editorH);
    lastTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

NorthWindPhaserEditor::~NorthWindPhaserEditor()
{
    // Order matters for a clean host shutdown:
    // 1) stop the only timer so no callback can fire into a half-destroyed editor
    stopTimer();
    presetBrowser.onSelect = nullptr;
    // 2) release attachments explicitly (they unregister parameter listeners)
    divisionAttachment.reset();
    modeAttachment.reset();
    densityAttachment.reset();
    colorAttachment.reset();
    syncAttachment.reset();
    preAttachment.reset();
    sliderAttachments.clear();
    // 3) detach the LookAndFeel before it is destroyed
    setLookAndFeel (nullptr);
}

void NorthWindPhaserEditor::setupKnob (juce::Slider& s, const char* paramId, bool big)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    s.setMouseDragSensitivity (big ? 320 : 240);
    addAndMakeVisible (s);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, s));
    if (auto* param = proc.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void NorthWindPhaserEditor::setupFader (juce::Slider& s, const char* paramId)
{
    s.setSliderStyle (juce::Slider::LinearVertical);
    s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (s);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, s));
    if (auto* param = proc.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void NorthWindPhaserEditor::setupChoiceButtons (juce::OwnedArray<juce::TextButton>& arr, const juce::StringArray& names,
                                                int groupId, const char* paramId, std::unique_ptr<juce::ParameterAttachment>& att)
{
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = arr.add (new juce::TextButton (names[i]));
        b->setRadioGroupId (groupId);
        b->setClickingTogglesState (true);
        b->onClick = [b, i, &att]
        {
            if (b->getToggleState() && att != nullptr)
                att->setValueAsCompleteGesture ((float) i);
        };
        addAndMakeVisible (b);
    }

    att = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter (paramId),
        [&arr] (float v)
        {
            const int idx = juce::roundToInt (v);
            for (int j = 0; j < arr.size(); ++j)
                arr[j]->setToggleState (j == idx, juce::dontSendNotification);
        }, nullptr);
    att->sendInitialUpdate();
}

void NorthWindPhaserEditor::resized()
{
    background.setBounds (getLocalBounds());
    scene.setBounds (0, 0, editorW, Background::sceneHeight);

    const juce::Rectangle<int> phaserArea (14, 218, 600, 394), windArea (626, 218, 300, 394);
    background.setSections (phaserArea, windArea);

    // preset bar (top right of the scene, above the pine)
    presetPrev.setBounds (466, 16, 26, 26);
    presetDisplay.setBounds (494, 16, 250, 26);
    presetNext.setBounds (746, 16, 26, 26);
    presetSave.setBounds (780, 16, 60, 26);
    presetDelete.setBounds (844, 16, 70, 26);
    presetNameEditor.setBounds (presetDisplay.getBounds());
    browserBackdrop.setBounds (getLocalBounds());
    presetBrowser.setBounds (494, 46, 250, 394);

    lcd.setBounds (26, 230, 474, 124);
    leds.setBounds (510, 232, 96, 120);

    // mode buttons
    for (int i = 0; i < modeButtons.size(); ++i)
        modeButtons[i]->setBounds (26 + i * 83, 364, 79, 26);

    std::vector<Background::Label> labels;
    auto label = [&labels] (const juce::String& t, juce::Rectangle<int> r, float size = 11.0f) { labels.push_back ({ t, r, size }); };

    // main knob row
    intensity.setBounds (28, 398, 104, 104);
    label ("INTENSITY", { 20, 504, 120, 14 }, 11.5f);
    juce::Slider* row[] { &rate, &depth, &centre, &feedback, &stereo };
    const char* rowNames[] { "RATE", "DEPTH", "CENTRE", "FEEDBACK", "STEREO" };
    for (int i = 0; i < 5; ++i)
    {
        const int cx = 196 + i * 92;
        row[i]->setBounds (cx - 37, 420, 74, 74);
        label (rowNames[i], { cx - 46, 504, 92, 14 });
    }

    // mode-specific row
    juce::Slider* small[] { &envSens, &envSpeed, &steps, &glide };
    const char* smallNames[] { "ENV SENS", "ENV SPEED", "STEPS", "GLIDE" };
    for (int i = 0; i < 4; ++i)
    {
        const int cx = 54 + i * 64;
        small[i]->setBounds (cx - 25, 534, 50, 50);
        label (smallNames[i], { cx - 31, 588, 62, 12 }, 9.5f);
    }

    label ("DENSITY", { 296, 534, 128, 12 }, 9.5f);
    for (int i = 0; i < densityButtons.size(); ++i)
        densityButtons[i]->setBounds (296 + i * 43, 552, 41, 26);

    label ("TEMPO", { 434, 534, 64, 12 }, 9.5f);
    syncButton.setBounds (434, 552, 64, 26);

    label ("DIVISION", { 506, 534, 96, 12 }, 9.5f);
    divDown.setBounds (506, 552, 22, 26);
    divisionLabel.setBounds (530, 552, 50, 26);
    divUp.setBounds (582, 552, 22, 26);

    label ("16 / 20 / 24 STAGES", { 296, 584, 128, 12 }, 8.5f);

    // wind section
    label ("NORTH WIND  -  COLORED NOISE", { 636, 226, 280, 14 }, 11.0f);
    for (int i = 0; i < colorButtons.size(); ++i)
        colorButtons[i]->setBounds (638 + i * 94, 248, 90, 26);

    gust.setBounds (652, 292, 72, 72);
    label ("GUST", { 638, 366, 100, 14 });
    follow.setBounds (652, 392, 72, 72);
    label ("FOLLOW", { 638, 466, 100, 14 });
    label ("ROUTING", { 634, 500, 108, 12 }, 9.5f);
    preButton.setBounds (636, 518, 108, 26);

    juce::Slider* faders[] { &windLevel, &mix, &output };
    const char* faderNames[] { "WIND", "MIX", "OUTPUT" };
    for (int i = 0; i < 3; ++i)
    {
        const int cx = 783 + i * 54;
        faders[i]->setBounds (cx - 22, 290, 44, 290);
        label (faderNames[i], { cx - 27, 584, 54, 14 });
    }

    background.setLabels (std::move (labels));
}

void NorthWindPhaserEditor::updateEnablement()
{
    const int mode = (int) proc.apvts.getRawParameterValue (ID::mode)->load();
    const int sync = proc.apvts.getRawParameterValue (ID::sync)->load() > 0.5f ? 1 : 0;
    if (mode == cachedMode && sync == cachedSync)
        return;
    cachedMode = mode;
    cachedSync = sync;

    auto enable = [] (juce::Component& c, bool on) { c.setEnabled (on); c.setAlpha (on ? 1.0f : 0.35f); };
    enable (envSens,  mode == envelopeMode);
    enable (envSpeed, mode == envelopeMode);
    enable (steps,    mode == stepMode);
    enable (glide,    mode == stepMode);
    for (auto* b : densityButtons) enable (*b, mode == dense);
    enable (rate,     mode != envelopeMode && ! sync);
    enable (syncButton, mode != envelopeMode);
    const bool divOn = sync && mode != envelopeMode;
    enable (divDown, divOn); enable (divUp, divOn); enable (divisionLabel, divOn);
}

void NorthWindPhaserEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) ((now - lastTime) * 0.001);
    lastTime = now;

    auto& t = proc.telemetry;
    const float sweep  = t.sweep.load (std::memory_order_relaxed);
    const float amount = t.amount.load (std::memory_order_relaxed);
    const float motion = t.motion.load (std::memory_order_relaxed);
    const float wind   = t.windLevel.load (std::memory_order_relaxed);
    const float gustV  = t.gust.load (std::memory_order_relaxed);
    const float env    = t.envelope.load (std::memory_order_relaxed);
    const int   step   = t.step.load (std::memory_order_relaxed);

    scene.advance (dt, sweep, amount, motion, wind, gustV);
    updateEnablement();

    // which control is the user touching? (polled - no listeners to unregister)
    for (auto& [s, name] : namedSliders)
        if (s->isMouseOverOrDragging() && s->isEnabled()) { lastTouched = s; lastTouchedTicks = 45; break; }
    if (lastTouchedTicks > 0 && --lastTouchedTicks == 0)
        lastTouched = nullptr;

    const int mode = cachedMode;
    LcdDisplay::State st;
    st.mode = juce::jlimit (0, (int) numModes - 1, mode);
    st.stages = t.stages.load (std::memory_order_relaxed);
    st.rateHz = t.effRateHz.load (std::memory_order_relaxed) * (mode == stepMode ? (float) steps.getValue() : 1.0f);
    st.effFeedback = t.effFeedback.load (std::memory_order_relaxed);
    st.mix = (float) mix.getValue();
    st.cornerHz = t.cornerHz.load (std::memory_order_relaxed);
    st.sweep = sweep;
    st.bpm = t.bpm.load (std::memory_order_relaxed);
    st.sync = cachedSync == 1;
    st.hostSynced = t.hostSynced.load (std::memory_order_relaxed);
    st.step = step;
    st.numSteps = (int) steps.getValue();
    st.division = divisionLabel.getText();
    if (lastTouched != nullptr)
    {
        for (auto& [s, name] : namedSliders)
            if (s == lastTouched) st.focusName = name;
        st.focusValue = lastTouched->getTextFromValue (lastTouched->getValue());
    }
    const int lvlPct = juce::roundToInt (windLevel.getValue() * 100.0);
    st.windText = lvlPct == 0 ? juce::String ("WIND  calm")
                              : "WIND " + colorNames()[colorAttachment != nullptr ? juce::jlimit (0, 2, (int) proc.apvts.getRawParameterValue (ID::noiseColor)->load()) : 0].toUpperCase()
                                    + " " + juce::String (lvlPct) + "%" + (preButton.getToggleState() ? " >PH" : " >OUT");
    lcd.setState (st);

    // indicator lights
    std::array<float, 6> led {};
    led[0] = (mode == envelopeMode || mode == stepMode) ? 0.0f : 0.15f + 0.85f * sweep;
    led[1] = mode == envelopeMode ? env : env * 0.35f;
    led[2] = mode == stepMode ? ((step % 2 == 0) ? 1.0f : 0.45f) : 0.0f;
    led[3] = cachedSync == 1 ? (st.hostSynced ? 1.0f : 0.4f) : 0.0f;
    led[4] = juce::jmin (1.0f, wind * 1.5f);
    if (t.outPeak.load (std::memory_order_relaxed) >= 0.99f) peakHoldTicks = 15;   // hold ~0.5 s
    led[5] = peakHoldTicks > 0 ? 1.0f : 0.0f;
    if (peakHoldTicks > 0) --peakHoldTicks;
    leds.setLevels (led);

    preButton.setButtonText (preButton.getToggleState() ? "INTO PHASER" : "POST MIX");

    if (deleteArmTicks > 0 && --deleteArmTicks == 0)
        presetDelete.setButtonText ("DELETE");
    updatePresetBar();
}

//==============================================================================
// Preset bar
//==============================================================================
void NorthWindPhaserEditor::updatePresetBar (bool force)
{
    const int version = proc.getPresetListVersion();
    const int index = proc.getCurrentPresetIndex();
    const bool modified = proc.isPresetModified();
    if (! force && version == shownPresetVersion && index == shownPresetIndex && modified == shownModified)
        return;

    shownPresetVersion = version;
    shownPresetIndex = index;
    shownModified = modified;

    presetDisplay.setText (proc.getCurrentPresetName(), modified, presetBrowser.isVisible());
    const bool canDelete = proc.isUserPreset (index) && ! saving;
    presetDelete.setEnabled (canDelete || saving);
    presetDelete.setAlpha ((canDelete || saving) ? 1.0f : 0.35f);
    if (! canDelete && deleteArmTicks > 0) { deleteArmTicks = 0; presetDelete.setButtonText ("DELETE"); }

    if (presetBrowser.isVisible())
        showBrowser (true);   // refresh the list contents
}

void NorthWindPhaserEditor::stepPreset (int delta)
{
    const int n = proc.getNumPresets();
    if (n <= 0) return;
    int idx = proc.getCurrentPresetIndex();
    idx = idx < 0 ? (delta > 0 ? 0 : n - 1) : (idx + delta + n) % n;
    proc.selectPreset (idx);
    updatePresetBar (true);
}

void NorthWindPhaserEditor::showBrowser (bool show)
{
    if (show)
    {
        if (saving) finishSave (false);
        proc.rescanUserPresets();      // pick up presets saved by other instances
        std::vector<PresetBrowser::Entry> entries;
        entries.push_back ({ "FACTORY", -1, true });
        for (int i = 0; i < numFactoryPresets; ++i)
            entries.push_back ({ proc.getProgramName (i), i, false });
        entries.push_back ({ "USER", -1, true });
        if (proc.getNumPresets() == numFactoryPresets)
            entries.push_back ({ "none yet - press SAVE", -2, true });
        for (int i = numFactoryPresets; i < proc.getNumPresets(); ++i)
            entries.push_back ({ proc.getProgramName (i), i, false });
        presetBrowser.setEntries (std::move (entries), proc.getCurrentPresetIndex());
        shownPresetVersion = proc.getPresetListVersion();
        if (! presetBrowser.isVisible())
        {
            browserBackdrop.setVisible (true);
            browserBackdrop.toFront (false);
            presetBrowser.setVisible (true);
            presetBrowser.toFront (false);
        }
    }
    else
    {
        presetBrowser.setVisible (false);
        browserBackdrop.setVisible (false);
    }
    presetDisplay.setText (proc.getCurrentPresetName(), proc.isPresetModified(), show);
}

void NorthWindPhaserEditor::beginSave()
{
    showBrowser (false);
    saving = true;
    const int idx = proc.getCurrentPresetIndex();
    // Suggest the current name when it's a user preset (quick overwrite); otherwise start fresh.
    presetNameEditor.setText (proc.isUserPreset (idx) ? proc.getCurrentPresetName() : juce::String(), false);
    presetNameEditor.setVisible (true);
    presetNameEditor.toFront (true);
    presetNameEditor.grabKeyboardFocus();
    presetNameEditor.selectAll();
    presetSave.setButtonText ("OK");
    presetDelete.setButtonText ("CANCEL");
    updatePresetBar (true);
}

void NorthWindPhaserEditor::finishSave (bool commit)
{
    if (! saving) return;
    saving = false;
    const auto name = presetNameEditor.getText().trim();
    presetNameEditor.setVisible (false);
    presetSave.setButtonText ("SAVE");
    presetDelete.setButtonText ("DELETE");
    if (commit && name.isNotEmpty())
        proc.saveUserPreset (name);
    updatePresetBar (true);
}
