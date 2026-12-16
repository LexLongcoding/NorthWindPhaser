#!/usr/bin/env python3
"""Builds docs/NorthWindPhaser-User-Manual.pdf from the screenshots in docs/images.

    pip install reportlab pillow
    python3 docs/build_manual.py
"""
import os, sys
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_LEFT, TA_CENTER
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Image,
                                Table, TableStyle, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "images")
OUT = os.path.join(HERE, "NorthWindPhaser-User-Manual.pdf")
VERSION = sys.argv[1] if len(sys.argv) > 1 else "1.0.0"

FONT_DIR = "/usr/share/fonts/truetype/dejavu"
pdfmetrics.registerFont(TTFont("Body", os.path.join(FONT_DIR, "DejaVuSans.ttf")))
pdfmetrics.registerFont(TTFont("Body-Bold", os.path.join(FONT_DIR, "DejaVuSans-Bold.ttf")))
pdfmetrics.registerFont(TTFont("Body-Italic", os.path.join(FONT_DIR, "DejaVuSans-Oblique.ttf")))
pdfmetrics.registerFont(TTFont("Mono", os.path.join(FONT_DIR, "DejaVuSansMono.ttf")))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold", italic="Body-Italic", boldItalic="Body-Bold")

NAVY = colors.HexColor("#0d1a2a")
SLATE = colors.HexColor("#1d3249")
ICE = colors.HexColor("#a6dcff")
ICE_PALE = colors.HexColor("#e8f5fd")
INK = colors.HexColor("#0f3350")
GREY = colors.HexColor("#5b6b7a")
RULE = colors.HexColor("#c9d6e2")

ss = {
    "h1": ParagraphStyle("h1", fontName="Body-Bold", fontSize=20, leading=25, textColor=NAVY, spaceBefore=4, spaceAfter=10),
    "h2": ParagraphStyle("h2", fontName="Body-Bold", fontSize=13.5, leading=18, textColor=SLATE, spaceBefore=12, spaceAfter=6),
    "body": ParagraphStyle("body", fontName="Body", fontSize=10, leading=14, textColor=colors.HexColor("#1c2733"), spaceAfter=6),
    "small": ParagraphStyle("small", fontName="Body", fontSize=9, leading=12.5, textColor=GREY),
    "cell": ParagraphStyle("cell", fontName="Body", fontSize=9.5, leading=13, textColor=colors.HexColor("#1c2733")),
    "cellb": ParagraphStyle("cellb", fontName="Body-Bold", fontSize=9.5, leading=13, textColor=NAVY),
    "head": ParagraphStyle("head", fontName="Body-Bold", fontSize=9.5, leading=13, textColor=colors.white),
    "bullet": ParagraphStyle("bullet", fontName="Body", fontSize=10, leading=14, leftIndent=16, bulletIndent=4,
                             textColor=colors.HexColor("#1c2733"), spaceAfter=3),
    "code": ParagraphStyle("code", fontName="Mono", fontSize=9, leading=13, textColor=INK, backColor=ICE_PALE,
                           borderPadding=(6, 8, 6, 8), spaceBefore=4, spaceAfter=10, leftIndent=8, rightIndent=8),
    "caption": ParagraphStyle("caption", fontName="Body-Italic", fontSize=8.8, leading=12, textColor=GREY,
                              alignment=TA_CENTER, spaceBefore=4, spaceAfter=12),
    "callout": ParagraphStyle("callout", fontName="Body", fontSize=10, leading=14.5, textColor=INK),
}

P = lambda t, s="body": Paragraph(t, ss[s])
B = lambda t: Paragraph(t, ss["bullet"], bulletText="\u2022")
W = letter[0] - 1.6 * inch   # content width


def img(name, width=W):
    from PIL import Image as PI
    path = os.path.join(IMG, name)
    w, h = PI.open(path).size
    return Image(path, width=width, height=width * h / w)


def table(rows, widths, header=True):
    data = []
    for r_i, row in enumerate(rows):
        out = []
        for c_i, cell in enumerate(row):
            style = "head" if header and r_i == 0 else ("cellb" if c_i == 0 else "cell")
            out.append(Paragraph(cell, ss[style]))
        data.append(out)
    t = Table(data, colWidths=[W * w for w in widths], repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 7), ("RIGHTPADDING", (0, 0), (-1, -1), 7),
          ("LINEBELOW", (0, 0), (-1, -1), 0.5, RULE)]
    if header:
        st += [("BACKGROUND", (0, 0), (-1, 0), SLATE)]
    for i in range(1 if header else 0, len(data)):
        if i % 2 == 0:
            st.append(("BACKGROUND", (0, i), (-1, i), colors.HexColor("#f4f8fb")))
    t.setStyle(TableStyle(st))
    return t


def callout(text):
    t = Table([[Paragraph(text, ss["callout"])]], colWidths=[W])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), ICE_PALE),
                           ("LINEBEFORE", (0, 0), (0, -1), 3, ICE),
                           ("LEFTPADDING", (0, 0), (-1, -1), 12), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 8), ("BOTTOMPADDING", (0, 0), (-1, -1), 8)]))
    return KeepTogether([t, Spacer(1, 10)])


# ---------------------------------------------------------------------------
def draw_cover(c, doc):
    pw, ph = letter
    c.saveState()
    c.setFillColor(NAVY)
    c.rect(0, 0, pw, ph, fill=1, stroke=0)
    # faint horizon glow
    c.linearGradient(0, ph * 0.2, 0, ph * 0.8, (NAVY, colors.HexColor("#1b3150"), NAVY), (0, 0.55, 1), extend=False)
    c.setFillAlpha(1); c.setStrokeAlpha(1)
    path = os.path.join(IMG, "ui_storm.png")
    iw = pw - 1.4 * inch
    ih = iw * 1240 / 1880
    c.drawImage(path, 0.7 * inch, 1.55 * inch, iw, ih)
    c.setStrokeColor(colors.HexColor("#c3ccd5")); c.setLineWidth(0.6)
    c.rect(0.7 * inch, 1.55 * inch, iw, ih, fill=0, stroke=1)

    c.setFillColor(colors.white)
    c.setFont("Body-Bold", 40)
    c.drawString(0.7 * inch, ph - 1.55 * inch, "NORTH WIND")
    c.setFillColor(ICE)
    c.setFont("Body-Bold", 17)
    c.drawString(0.74 * inch, ph - 1.95 * inch, "P H A S E R")
    c.setFillColor(colors.HexColor("#b9c7d4"))
    c.setFont("Body", 12)
    c.drawString(0.74 * inch, ph - 2.4 * inch, "User Manual  \u00b7  Version " + VERSION)
    c.setFont("Body", 10.5)
    c.drawString(0.74 * inch, ph - 2.7 * inch, "4\u201324-stage phaser with a colored-noise wind generator  \u00b7  VST3 / AU")

    c.setFillColor(colors.HexColor("#7d8894"))
    c.setFont("Body", 9)
    c.drawString(0.7 * inch, 0.8 * inch, "North Wind Audio")
    c.drawRightString(pw - 0.7 * inch, 0.8 * inch, "github.com/LexLongcoding/NorthWindPhaser")
    c.restoreState()


def draw_page(c, doc):
    pw, ph = letter
    c.saveState()
    c.setFillColor(NAVY)
    c.rect(0, ph - 0.42 * inch, pw, 0.42 * inch, fill=1, stroke=0)
    c.setFillColor(ICE)
    c.rect(0, ph - 0.45 * inch, pw, 0.03 * inch, fill=1, stroke=0)
    c.setFillColor(colors.white)
    c.setFont("Body-Bold", 8.5)
    c.drawString(0.8 * inch, ph - 0.27 * inch, "NORTH WIND PHASER")
    c.setFillColor(colors.HexColor("#b9c7d4"))
    c.setFont("Body", 8.5)
    c.drawRightString(pw - 0.8 * inch, ph - 0.27 * inch, "User Manual  \u00b7  v" + VERSION)
    c.setStrokeColor(RULE); c.setLineWidth(0.5)
    c.line(0.8 * inch, 0.62 * inch, pw - 0.8 * inch, 0.62 * inch)
    c.setFillColor(GREY); c.setFont("Body", 8.5)
    c.drawRightString(pw - 0.8 * inch, 0.42 * inch, str(doc.page))
    c.restoreState()


# ---------------------------------------------------------------------------
story = [NextPageTemplate("body"), PageBreak()]

# 1. Welcome ------------------------------------------------------------------
story += [
    P("Welcome", "h1"),
    P("North Wind Phaser is a stereo phaser that goes from a gentle, liquid shimmer to dense, metallic swirls "
      "and resonant, aggressive sweeps. Its built-in <b>North Wind</b> generator adds colored noise, from a light "
      "breeze to a howling gust. The noise can run through the phaser to make classic \u201cwind\u201d "
      "textures, or sit cleanly on top of the mix."),
    P("Highlights", "h2"),
    B("Seven phaser modes: Classic 4, 8-Stage, 12-Stage, Dense (16/20/24), Feedback, Envelope and Step."),
    B("<b>Intensity</b> macro: one knob that takes any mode from subtle to intense."),
    B("Tempo sync locked to your host\u2019s bar position, with straight and triplet divisions."),
    B("White, pink and brown noise at matched levels, with gusts, an input-follow gate and pre/post routing."),
    B("A backlit LCD with a live frequency-response curve, plus indicator lights for LFO, envelope, steps, sync, wind and peak."),
    B("A small pine tree that bends in the wind according to the effect\u2019s speed and amount and the wind level."),
    B("Zero latency, low CPU, fully automatable. Designed to close cleanly so it never stalls your DAW on exit."),
    Spacer(1, 6),
    img("tree.png", W * 0.55),
    P("The pine reacts to the effect: the faster and deeper the sweep, and the stronger the wind, the harder it bends.", "caption"),
]

# 2. Installation ----------------------------------------------------------------
story += [
    PageBreak(),
    P("Installation", "h1"),
    P("System requirements", "h2"),
    table([["Platform", "Requirements"],
           ["Windows", "Windows 10 or 11 (64-bit). A VST3 host such as Cubase, Nuendo, Studio One, Reaper, Ableton Live or FL Studio."],
           ["macOS", "macOS 11 Big Sur or later, Apple Silicon or Intel (universal binary). VST3 or Audio Unit host such as Logic Pro, Cubase or Live."]],
          [0.22, 0.78]),
    Spacer(1, 8),
    P("Windows (Cubase and other VST3 hosts)", "h2"),
    B("Download <b>NorthWindPhaser-Windows-VST3.zip</b> from the Releases page of the GitHub repository."),
    B("Unzip it. Inside is a folder called <b>North Wind Phaser.vst3</b>."),
    B("Copy that whole folder to <font name='Mono'>C:\\Program Files\\Common Files\\VST3\\</font>."),
    B("In Cubase, open <b>Studio \u203a VST Plug-in Manager</b> and click <b>Rescan</b> (or restart Cubase)."),
    B("Insert it on a track. It\u2019s listed under <b>Modulation \u203a North Wind Phaser</b>."),
    P("macOS", "h2"),
    B("Download <b>NorthWindPhaser-macOS.zip</b> and unzip it."),
    B("Copy <b>North Wind Phaser.vst3</b> to <font name='Mono'>~/Library/Audio/Plug-Ins/VST3/</font> "
      "and <b>North Wind Phaser.component</b> to <font name='Mono'>~/Library/Audio/Plug-Ins/Components/</font>."),
    B("These builds are not notarized by Apple. If macOS blocks the plug-in, run this once in Terminal:"),
    P("xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/\"North Wind Phaser.vst3\"<br/>"
      "xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/\"North Wind Phaser.component\"", "code"),
    P("Standalone app", "h2"),
    P("Each release also includes a standalone app for trying the effect without a DAW. Open its <b>Options</b> "
      "menu to choose your audio interface."),
    P("Building from source", "h2"),
    P("You need CMake 3.22+ and Visual Studio 2022 (Windows) or Xcode (macOS). JUCE downloads automatically:"),
    P("cmake -B build<br/>cmake --build build --config Release --target NorthWindPhaser_VST3", "code"),
]

# 3. Quick start --------------------------------------------------------------------
story += [
    PageBreak(),
    P("Quick Start", "h1"),
    P("Put North Wind Phaser on a pad, synth or guitar track and press play. From the defaults:"),
    B("<b>Pick a mode.</b> Start with <b>CLASSIC 4</b> for a gentle swirl, or <b>8-STAGE</b> for a stronger sweep."),
    B("<b>Or start from a preset:</b> click the preset name at the top of the window and pick one of the 15 factory presets."),
    B("<b>Turn INTENSITY</b> to taste: left for a subtle shimmer, right for a deep, resonant phase."),
    B("<b>Set RATE</b> (or press <b>SYNC</b> and choose a division) to control how fast it sweeps."),
    B("<b>Leave MIX at 50%</b> for the deepest notches. Lower it for a gentler effect."),
    B("<b>Add wind:</b> raise the <b>WIND</b> fader, choose <b>PINK</b>, and turn up <b>GUST</b>."),
    Spacer(1, 4),
    callout("<b>Tip:</b> double-click any knob or fader to return it to its default. Hover over or drag a control "
            "and its exact value appears on the bottom line of the LCD."),
    P("Interface overview", "h2"),
    img("ui.png", W * 0.42),
    P("The main window. Phaser controls are on the left, the North Wind generator and output faders are on the right.", "caption"),
    table([["Area", "What\u2019s there"],
           ["Preset bar", "Preset name (click for the list), previous/next arrows, SAVE and DELETE."],
           ["Scene", "Mountain horizon with the animated pine and wind streaks. Purely visual, but it shows how much movement the effect is making."],
           ["LCD + lights", "Current mode, rate, feedback, mix, a live response curve and the value of the control you\u2019re touching. Six lights show activity."],
           ["Mode bar", "Seven buttons that select the phaser mode."],
           ["Main knobs", "Intensity, Rate, Depth, Centre, Feedback and Stereo."],
           ["Mode row", "Controls that only apply to some modes. Inactive ones are dimmed."],
           ["Right panel", "North Wind noise color, Gust, Follow and Routing, plus the Wind, Mix and Output faders."]],
          [0.22, 0.78]),
]

# 3b. Presets -------------------------------------------------------------------------
story += [
    PageBreak(),
    P("Presets", "h1"),
    P("The preset bar sits at the top right of the window. Click the preset name to open the list, or use the "
      "<b>&lt;</b> and <b>&gt;</b> arrows to step through presets one at a time. An asterisk after the name "
      "(for example <font name='Mono'>Blizzard *</font>) means you have changed a control since the preset was loaded."),
    img("presets.png", W * 0.5),
    P("The preset list, with the factory presets first and your own presets below.", "caption"),
    P("Saving your own presets", "h2"),
    B("Set the controls the way you want, then click <b>SAVE</b>."),
    B("Type a name and press <b>Enter</b> (or click <b>OK</b>). Press <b>Esc</b> or click <b>CANCEL</b> to back out."),
    B("Saving with the name of an existing user preset overwrites it. When a user preset is loaded, SAVE suggests its name, so updating it is one click."),
    B("To delete a user preset, load it and click <b>DELETE</b>, then click <b>SURE?</b> within three seconds. Factory presets can\u2019t be deleted."),
    P("User presets are stored as <font name='Mono'>.nwpreset</font> files in "
      "<font name='Mono'>Documents/North Wind Audio/North Wind Phaser/Presets</font>, so every project and every "
      "instance of the plug-in can use them, and you can back them up or share them by copying the files."),
    P("Presets in Cubase", "h2"),
    P("The plug-in\u2019s preset list is also its program list, so Cubase\u2019s preset field in the plug-in window "
      "always shows the same preset as the plug-in: pick a preset in either place and the other follows. "
      "Your project remembers which preset was loaded, together with any changes you made after loading it."),
    callout("<b>Note:</b> Cubase reads the length of a plug-in\u2019s program list when the plug-in loads, so the list has "
            "16 spare user slots, shown as <i>(empty)</i>. A preset you save appears in the plug-in\u2019s own list straight away. "
            "If you save more than 16 new presets in one session, reload the plug-in to see the extra ones in Cubase\u2019s list."),
    P("Factory presets", "h2"),
    table([["Preset", "Character"],
           ["INIT", "All controls at their defaults. A clean starting point."],
           ["Gentle Breeze", "CLASSIC 4, slow and subtle. Good on keys and clean guitar."],
           ["Liquid Glass", "CLASSIC 4 with more feedback and a wide stereo image."],
           ["Arctic Swirl", "12-STAGE, slow and deep swirl for pads."],
           ["Frozen Lake", "8-STAGE, very slow sweep with a breath of pink wind through the phaser."],
           ["Steel Aurora", "DENSE (24), metallic and shimmering."],
           ["Glacier Grind", "DENSE (20), synced to 2 bars with negative feedback."],
           ["Howling Jet", "FEEDBACK mode, the classic resonant jet sweep."],
           ["Negative Pole", "FEEDBACK mode with negative feedback: hollow and sharp."],
           ["Snowdrift Envelope", "ENVELOPE mode, smooth and touch-sensitive."],
           ["Frostbite Funk", "ENVELOPE mode, fast and squelchy for bass and plucks."],
           ["Ice Steps", "STEP mode, 1/16 steps with a short glide."],
           ["Crystal Sequencer", "STEP mode, 16 gliding 1/8 steps."],
           ["Tempo Tide", "8-STAGE synced to one bar, 180\u00b0 stereo."],
           ["Blizzard", "12-STAGE, fast sweep with gusty brown wind."],
           ["North Wind", "8-STAGE with pink wind that gusts and follows your playing."]],
          [0.28, 0.72]),
]

# 4. Modes ---------------------------------------------------------------------------
story += [
    PageBreak(),
    P("Phaser Modes", "h1"),
    P("A phaser splits the signal into a dry path and a path through a chain of <i>all-pass</i> filters, then mixes them. "
      "Where the two paths cancel, notches form in the spectrum, and sweeping those notches creates the effect. "
      "More stages mean more notches and a thicker, more complex sound."),
    table([["Mode", "Stages", "Character", "Good for"],
           ["CLASSIC 4", "4", "Gentle, liquid movement: two broad notches.", "Electric piano, clean guitar, subtle pad motion."],
           ["8-STAGE", "8", "A more pronounced sweeping character.", "Synth leads, strummed guitar, classic \u201970s swoosh."],
           ["12-STAGE", "12", "Deep, complex swirling, with stages slightly staggered for extra depth.", "Pads, ambient beds, drum buses."],
           ["DENSE", "16 / 20 / 24", "Dense, almost metallic movement. Stages are spread across the spectrum, so the many notches sound like a comb. Pick the count with the DENSITY buttons.", "Sound design, risers, metallic drones."],
           ["FEEDBACK", "6", "Resonant, sharper and more aggressive. Strong saturated feedback makes whistling peaks between the notches.", "Aggressive synths, distorted guitar, jet sweeps."],
           ["ENVELOPE", "8", "Follows the dynamics of the input: louder playing pushes the sweep higher.", "Funky synth bass, plucks, expressive keys."],
           ["STEP", "8", "Rhythmic, sequenced movement: the notches jump between positions in a pattern.", "Tempo-synced chops, gated pads, EDM."]],
          [0.15, 0.12, 0.42, 0.31]),
    Spacer(1, 8),
    callout("<b>Subtle to intense:</b> the modes are ordered roughly from gentlest to wildest. Within any mode, "
            "the <b>INTENSITY</b> knob covers that whole range too."),
    P("Envelope mode", "h2"),
    P("<b>ENV SENS</b> sets how far a given input level pushes the sweep. Raise it for quiet sources and lower it for hot ones. "
      "<b>ENV SPEED</b> sets how quickly the follower reacts: left is slow and smooth, right is fast and snappy. "
      "With <b>STEREO</b> above 0\u00b0, the right channel responds along a different curve, which widens the image. RATE has no effect in this mode."),
    P("Step mode", "h2"),
    P("<b>STEPS</b> (2\u201316) sets how many positions are in the sequence, and <b>GLIDE</b> sets how smoothly it moves "
      "between them, from a hard jump to a smooth slide. With <b>SYNC</b> on, <b>DIVISION</b> sets the length of each step, "
      "so 1/16 with 8 steps repeats every half bar. With SYNC off, RATE sets the stepping speed. The LCD shows the sequence as a row of dots."),
]

# 5. Controls ------------------------------------------------------------------------
story += [
    PageBreak(),
    P("Control Reference", "h1"),
    img("controls.png", W * 0.58),
    P("Main knobs (top row) and mode-specific controls (bottom row).", "caption"),
    table([["Control", "Range", "Description"],
           ["INTENSITY", "0\u2013100%", "Macro control. Scales the sweep depth (25\u2013100% of DEPTH) and the feedback together, from subtle to intense."],
           ["RATE", "0.02\u201310 Hz", "LFO speed when SYNC is off. In Step mode it sets the stepping speed. Inactive in Envelope mode."],
           ["DEPTH", "0\u2013100%", "How far the notches sweep, up to \u00b13 octaves around CENTRE."],
           ["CENTRE", "150 Hz\u20134 kHz", "The middle of the sweep. Low values sound dark and throaty, high values airy."],
           ["FEEDBACK", "\u2212100 to +100%", "Feeds the phased signal back into the chain. Positive and negative settings give different notch patterns. In FEEDBACK mode it is always strong and saturated."],
           ["STEREO", "0\u2013180\u00b0", "Offsets the right channel\u2019s sweep. 0\u00b0 is mono-compatible; 90\u2013180\u00b0 sounds wide."],
           ["SYNC", "On / Off", "Locks the sweep to host tempo and bar position, so it stays in the same place every time you play the song."],
           ["DIVISION", "4 bars \u2013 1/32", "Length of one sweep cycle (or one step in Step mode). Includes 1/8T and 1/16T triplets."],
           ["ENV SENS / ENV SPEED", "0\u2013100%", "Envelope mode only. See Phaser Modes."],
           ["STEPS / GLIDE", "2\u201316 / 0\u2013100%", "Step mode only. See Phaser Modes."],
           ["DENSITY", "16 / 20 / 24", "Dense mode only: number of stages."],
           ["MIX", "0\u2013100%", "Dry/wet balance. 50% gives the deepest notches, 100% gives pure vibrato-like phase shift."],
           ["OUTPUT", "\u221224 to +12 dB", "Final output level."]],
          [0.2, 0.17, 0.63]),
]

# 6. Wind ----------------------------------------------------------------------------
wind_table = table([["Control", "Description"],
                    ["WHITE / PINK / BROWN", "Noise color. White is bright and hissy, pink is balanced like natural wind, and brown is deep and rumbling. All three are level-matched."],
                    ["GUST", "At 0% the wind is steady. Turning it up adds random swells and a resonant filter that sweeps with each gust, which makes the whistle of wind through trees."],
                    ["FOLLOW", "At 0% the wind blows all the time. At 100% it only blows while you play: the noise follows the input level, so it stops in the gaps."],
                    ["ROUTING", "INTO PHASER: the noise goes through the phaser and gets swept along with your sound, the classic \u201cwind\u201d texture. "
                                "POST MIX: the noise is added clean, after the phaser."],
                    ["WIND (fader)", "Noise level. The bottom of the fader turns the generator off completely and uses no CPU."]],
                   [0.27, 0.73])
wind_row = Table([[img("wind.png", W * 0.36), wind_table]], colWidths=[W * 0.38, W * 0.62])
wind_row.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (-1, -1), 0),
                              ("RIGHTPADDING", (0, 0), (0, 0), 10)]))
wind_table._argW = [W * 0.62 * 0.3, W * 0.62 * 0.7]

story += [
    PageBreak(),
    P("The North Wind Generator", "h1"),
    P("North Wind is a noise source built for atmosphere. Use it to add air to a pad, a snowy hiss to a lo-fi keyboard, "
      "or, with the routing set to INTO PHASER, the classic sweeping \u201cwind\u201d of a phased noise generator."),
    wind_row,
    Spacer(1, 10),
    callout("<b>Making wind:</b> set ROUTING to INTO PHASER, choose PINK or BROWN, set GUST to about 60% and bring up the WIND fader. "
            "Use 8-STAGE or 12-STAGE with a slow RATE (0.1\u20130.3 Hz). Turn MIX up toward 70% for a deeper whoosh."),
]

# 7. Display ---------------------------------------------------------------------------
story += [
    CondPageBreak(4.5 * inch),
    P("The Display and Indicators", "h1"),
    img("lcd.png"),
    P("The LCD and indicator lights.", "caption"),
    P("The left side of the LCD shows the mode and its character, the number of stages, the rate (or sync division and tempo), "
      "the effective feedback and the mix. The bottom line shows the value of the control under your mouse, or the wind status "
      "when you\u2019re not touching anything (for example, <font name='Mono'>WIND PINK 55% &gt;PH</font> means pink noise at 55%, routed into the phaser)."),
    P("The right side draws the live frequency response, 20 Hz to 20 kHz. The valleys are the notches, and the dotted line marks the current sweep position."),
    table([["Light", "Meaning"],
           ["LFO", "Pulses with the sweep in the LFO modes."],
           ["ENV", "Shows the input envelope. Brightest in Envelope mode."],
           ["STEP", "Flashes with each step in Step mode."],
           ["SYNC", "Dim when SYNC is on but the host is stopped; bright when locked to a playing host."],
           ["WIND", "Shows the noise level, including gusts."],
           ["PEAK", "Lights when the output reaches 0 dBFS. Turn OUTPUT down."]],
          [0.2, 0.8]),
]

# 8. Recipes ---------------------------------------------------------------------------
story += [
    PageBreak(),
    P("Sound Recipes", "h1"),
    P("Starting points. Unlisted controls stay at their defaults."),
    table([["Recipe", "Settings"],
           ["Liquid Rhodes", "CLASSIC 4 \u00b7 Intensity 35% \u00b7 Rate 0.25 Hz \u00b7 Feedback +10% \u00b7 Stereo 90\u00b0 \u00b7 Mix 50%"],
           ["\u201970s Jet Sweep", "FEEDBACK \u00b7 Intensity 85% \u00b7 Rate 0.12 Hz \u00b7 Centre 1.2 kHz \u00b7 Feedback +80% \u00b7 Mix 55%"],
           ["Deep Pad Swirl", "12-STAGE \u00b7 Intensity 70% \u00b7 Sync 2 bars \u00b7 Depth 90% \u00b7 Stereo 140\u00b0 \u00b7 Mix 50%"],
           ["Metal Drone", "DENSE (24) \u00b7 Intensity 100% \u00b7 Rate 0.06 Hz \u00b7 Feedback \u221260% \u00b7 Centre 900 Hz"],
           ["Funky Envelope", "ENVELOPE \u00b7 Env Sens 70% \u00b7 Env Speed 65% \u00b7 Feedback +45% \u00b7 Centre 500 Hz \u00b7 Mix 60%"],
           ["Sequenced Chop", "STEP \u00b7 Sync 1/16 \u00b7 Steps 8 \u00b7 Glide 10% \u00b7 Intensity 80% \u00b7 Feedback +40%"],
           ["Northern Gale", "8-STAGE \u00b7 Rate 0.15 Hz \u00b7 Wind: Brown, Gust 75%, Into Phaser, Wind fader 70% \u00b7 Mix 65%"],
           ["Breathing Pad", "CLASSIC 4 \u00b7 Intensity 40% \u00b7 Wind: Pink, Gust 40%, Follow 100%, Post Mix, Wind fader 35%"]],
          [0.24, 0.76]),
    Spacer(1, 10),
    CondPageBreak(3.6 * inch),
    P("Tips and Troubleshooting", "h1"),
    table([["Situation", "What to do"],
           ["PEAK light comes on", "High Feedback and Intensity, especially in CLASSIC 4 and 8-STAGE, can add about +7 dB at the resonant peaks. Lower OUTPUT or FEEDBACK."],
           ["Effect sounds thin or weak", "Set MIX near 50%; notches are shallow at very low or very high mix. Raise DEPTH or INTENSITY."],
           ["Envelope mode barely moves", "Raise ENV SENS. Quiet sources need more sensitivity."],
           ["Sweep doesn\u2019t follow the song", "Turn SYNC on. The SYNC light goes bright once the host transport is playing."],
           ["Wind keeps going after I stop playing", "Raise FOLLOW to gate the wind with the input."],
           ["Plug-in missing in Cubase", "Check the .vst3 folder is in C:\\Program Files\\Common Files\\VST3, then Rescan in the VST Plug-in Manager. Make sure it isn\u2019t on the blocklist."],
           ["Blocked on macOS", "Run the xattr commands from the Installation section."]],
          [0.3, 0.7]),
]

# 9. Specs ---------------------------------------------------------------------------
story += [
    PageBreak(),
    P("Technical Notes", "h1"),
    table([["Item", "Detail"],
           ["Formats", "VST3 (Windows, macOS), Audio Unit (macOS), Standalone"],
           ["Channels", "Mono\u2192mono or stereo\u2192stereo"],
           ["Latency", "0 samples"],
           ["Sample rates", "Any rate supported by the host (44.1\u2013192 kHz tested)"],
           ["Phaser core", "Up to 24 first-order all-pass stages per channel, with coefficients interpolated every 32 samples for zipper-free sweeps"],
           ["Noise", "Xorshift white noise; Paul Kellet pink filter; leaky-integrator brown; state-variable gust filter"],
           ["Parameters", "21, all automatable. Settings and the loaded preset are saved with your project."],
           ["Presets", "15 factory presets plus INIT. User presets are XML files (.nwpreset) in Documents/North Wind Audio/North Wind Phaser/Presets."],
           ["Built with", "JUCE 8 (C++17)"]],
          [0.25, 0.75]),
    P("Clean shutdown", "h2"),
    P("Some plug-in interfaces can stall or crash a DAW when the project or program is closed. North Wind Phaser is designed to avoid this:"),
    B("No OpenGL, no background threads, no locks and no pop-up windows or menus that could outlive the plug-in window."),
    B("A single 30 fps animation timer, stopped first when the window closes. Every control is then disconnected in a fixed order."),
    B("The audio engine only passes simple numeric values to the interface; neither side ever waits on the other."),
    B("The background art is drawn once and cached, so the animation uses very little CPU."),
    P("These behaviours are covered by automated tests that open and close the interface repeatedly while audio is running.", "small"),
]

# ---------------------------------------------------------------------------
doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=0.8 * inch, rightMargin=0.8 * inch,
                      topMargin=0.8 * inch, bottomMargin=0.85 * inch,
                      title="North Wind Phaser \u2013 User Manual", author="North Wind Audio",
                      subject="North Wind Phaser v" + VERSION)
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate("cover", frames=[frame], onPage=draw_cover),
                      PageTemplate("body", frames=[frame], onPage=draw_page)])
doc.build(story)
print("wrote", OUT)
