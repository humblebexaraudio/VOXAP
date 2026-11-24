#!/usr/bin/env python3
"""Builds "VoxAP User Guide.pdf" next to this script.

    pip install reportlab
    python3 docs/make_user_guide.py

Screenshots come from docs/images (rendered from the plug-in's own drawing code).
"""
import os
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.platypus import (Image, KeepTogether, ListFlowable, ListItem, PageBreak, Paragraph,
                                SimpleDocTemplate, Spacer, Table, TableStyle)

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
OUT = os.path.join(HERE, "VoxAP User Guide.pdf")
VERSION = "1.1.0"

INK = colors.HexColor("#1f2329")
MUTED = colors.HexColor("#5f6670")
ACCENT = colors.HexColor("#c77a12")
RULE = colors.HexColor("#d5d9de")
HEAD_BG = colors.HexColor("#2a2e35")
ZEBRA = colors.HexColor("#f4f5f7")

ss = getSampleStyleSheet()
body = ParagraphStyle("body", parent=ss["BodyText"], fontName="Helvetica", fontSize=10.2, leading=14.2,
                      textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=8.8, leading=12, textColor=MUTED)
cell = ParagraphStyle("cell", parent=body, fontSize=9.2, leading=12.4, spaceAfter=0)
cellb = ParagraphStyle("cellb", parent=cell, fontName="Helvetica-Bold")
headc = ParagraphStyle("headc", parent=cell, fontName="Helvetica-Bold", textColor=colors.white)
h1 = ParagraphStyle("h1", parent=body, fontName="Helvetica-Bold", fontSize=17, leading=21, spaceBefore=10,
                    spaceAfter=8, textColor=INK)
h2 = ParagraphStyle("h2", parent=body, fontName="Helvetica-Bold", fontSize=12.5, leading=16, spaceBefore=10,
                    spaceAfter=4, textColor=ACCENT)
code = ParagraphStyle("code", parent=body, fontName="Courier", fontSize=9, leading=12,
                      backColor=colors.HexColor("#f1f2f4"), borderPadding=(4, 6, 4, 6), spaceBefore=2, spaceAfter=8)
caption = ParagraphStyle("caption", parent=small, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10)


def P(t, s=body):
    return Paragraph(t, s)


def bullets(items, style=body):
    return ListFlowable([ListItem(P(i, style), leftIndent=12) for i in items],
                        bulletType="bullet", start="•", leftIndent=14, bulletFontSize=9)


def steps(items):
    return ListFlowable([ListItem(P(i), leftIndent=16) for i in items], bulletType="1", leftIndent=18,
                        bulletFontName="Helvetica-Bold", bulletFontSize=9.5)


def table(rows, widths, header=True):
    data = [[P(c, headc if (header and r == 0) else (cellb if c_i == 0 else cell)) for c_i, c in enumerate(row)]
            for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    style = [("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
             ("LEFTPADDING", (0, 0), (-1, -1), 6), ("RIGHTPADDING", (0, 0), (-1, -1), 6),
             ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE)]
    if header:
        style.append(("BACKGROUND", (0, 0), (-1, 0), HEAD_BG))
    for r in range(1 if header else 0, len(rows)):
        if r % 2 == 0:
            style.append(("BACKGROUND", (0, r), (-1, r), ZEBRA))
    t.setStyle(TableStyle(style))
    return t


def shot(name, width, cap=None):
    # Embed as a high-quality JPEG so the PDF stays small.
    import io
    from PIL import Image as PILImage
    im = PILImage.open(os.path.join(IMG, name)).convert("RGB")
    w, h = im.size
    buf = io.BytesIO()
    im.save(buf, "JPEG", quality=88, optimize=True)
    buf.seek(0)
    out = [Image(buf, width=width, height=width * h / w)]
    if cap:
        out.append(P(cap, caption))
    return out


def on_page(canvas, doc):
    canvas.saveState()
    canvas.setFont("Helvetica", 8)
    canvas.setFillColor(MUTED)
    canvas.drawString(0.8 * inch, 0.5 * inch, f"VoxAP {VERSION} User Guide  ·  Humble Bexar Audio")
    canvas.drawRightString(letter[0] - 0.8 * inch, 0.5 * inch, str(doc.page))
    canvas.setStrokeColor(RULE)
    canvas.line(0.8 * inch, 0.65 * inch, letter[0] - 0.8 * inch, 0.65 * inch)
    canvas.restoreState()


def on_first_page(canvas, doc):
    canvas.saveState()
    canvas.setFillColor(colors.HexColor("#22262c"))
    canvas.rect(0, letter[1] - 3.2 * inch, letter[0], 3.2 * inch, stroke=0, fill=1)
    icon = 1.0 * inch
    canvas.drawImage(BEAR_ICON, (letter[0] - icon) / 2, letter[1] - 0.3 * inch - icon, icon, icon, mask="auto")
    canvas.setFillColor(colors.white)
    canvas.setFont("Helvetica-Bold", 34)
    canvas.drawString(0.8 * inch, letter[1] - 2.05 * inch, "VoxAP")
    canvas.setFont("Helvetica", 14)
    canvas.drawString(0.8 * inch, letter[1] - 2.4 * inch, "Vocal autopilot  ·  User guide")
    canvas.setFillColor(colors.HexColor("#ffc46b"))
    canvas.setFont("Helvetica-Bold", 10)
    canvas.drawString(0.8 * inch, letter[1] - 2.75 * inch, f"HUMBLE BEXAR AUDIO   ·   VERSION {VERSION}")
    canvas.restoreState()
    on_page(canvas, doc)


W = letter[0] - 1.6 * inch
story = [Spacer(1, 2.65 * inch)]

# ---------------------------------------------------------------- intro
story += [
    P("VoxAP (the AP stands for autopilot) rides a vocal's level the way an engineer rides a fader. "
      "It pushes up quiet words and pulls back loud ones so the vocal stays at the level you set. "
      "Because it moves the gain smoothly instead of squashing peaks like a compressor, the performance keeps "
      "its natural dynamics. It can also write its moves to your DAW as automation, so you can see and edit "
      "every one of them."),
]
story += shot("silver.png", W, "VoxAP, Silver finish")
story += [
    P("Formats: <b>AU</b> and <b>VST3</b> on macOS, <b>VST3</b> on Windows, <b>AUv3</b> on iPhone and iPad, "
      "plus a standalone app on each.", small),
    PageBreak(),
]

# ---------------------------------------------------------------- how it works
story += [
    P("How it works", h1),
    bullets([
        "<b>Listens</b> to the vocal's short-term level, weighted the way the ear hears a voice.",
        "<b>Decides whether it's singing.</b> Below the Vocal Sensitivity line it treats the sound as breaths, "
        "bleed or room noise and <b>holds</b> the fader where it is instead of turning the noise up. It also "
        "won't chase the tail of a word as it dies away.",
        "<b>Moves the fader</b> toward the Target, never further than the Range allows and never faster than "
        "Speed allows. It turns loud words down twice as fast as it turns quiet ones up.",
        "<b>Follows the music</b> (optional): with a sidechain from your music bus, the target rises in loud "
        "choruses and settles back in quiet verses.",
        "<b>Looks ahead</b> (optional): the audio is delayed by 10 ms so the fader is already moving when a "
        "loud word arrives. Your DAW compensates for this automatically.",
    ]),
]

# ---------------------------------------------------------------- controls
story += [
    P("Controls", h1),
    table([
        ["Control", "Range", "What it does"],
        ["TARGET", "−40 to 0 dB", "The level you want the vocal to sit at. Shown as the pink dashed line on the graph."],
        ["RANGE LOW", "−24 to 0 dB", "The most VoxAP may turn the vocal down."],
        ["RANGE HIGH", "0 to +24 dB", "The most VoxAP may turn the vocal up. The allowed range is shaded on the "
                                      "graph and the fader."],
        ["VOCAL SENS", "0–100 %", "How quiet a passage can be and still be ridden. Turn it down if gaps, breaths "
                                  "or bleed get louder; up if soft phrases are ignored. The VOCAL lamp lights "
                                  "while it rides."],
        ["MUSIC SENS", "0–100 %", "Needs a sidechain from the music bus. Raises the vocal target when the music "
                                  "gets louder than usual and lowers it in quiet parts. At 100 % the target "
                                  "moves as much as the music does (up to ±12 dB)."],
        ["SPEED", "30 ms to 1.5 s", "How fast the fader moves. Fast catches single words; slow rides whole "
                                    "phrases."],
        ["OUTPUT", "−24 to +24 dB", "Output trim."],
        ["LOOKAHEAD 10 MS", "on/off", "Moves the fader before loud words arrive. Adds 10 ms of latency, which "
                                      "the DAW compensates."],
        ["LIVE / WRITE / READ", "mode", "See <i>Modes and automation</i>."],
        ["Rider fader", "−24 to +24 dB", "Shows the fader's position. In READ mode you can drag it; "
                                         "double-click returns it to 0 dB."],
        ["FINISH", "8 small round swatches", "Bottom left of the faceplate. Changes the faceplate colour (see <i>Faceplate "
                                 "finishes</i>). Right-clicking the faceplate or clicking the VOXAP logo gives the same "
                                 "choices."],
        ["? INSTRUCTIONS", "button", "Bottom right. Opens the built-in quick instructions."],
    ], [1.35 * inch, 1.05 * inch, W - 2.4 * inch]),
    Spacer(1, 6),
    P("<b>Knobs:</b> drag up or down. Double-click to return to the default. Click the amber number to type a "
      "value. Hover over a control to see a short tip."),
]

# ---------------------------------------------------------------- modes
story += [
    P("Modes and automation", h1),
    table([
        ["Mode", "What it does"],
        ["LIVE", "Rides the vocal in real time. Nothing is sent to the DAW."],
        ["WRITE", "Rides in real time and sends every move to the DAW as the <b>Ride</b> parameter, so the DAW "
                  "can record it as automation."],
        ["READ", "Stops listening and plays back the Ride automation. Drag the fader to change a move by hand."],
    ], [1.0 * inch, W - 1.0 * inch]),
    Spacer(1, 6),
    P("A typical session", h2),
    steps([
        "Set up VoxAP in <b>LIVE</b> until it sounds right.",
        "Switch to <b>WRITE</b>. Put the vocal track's automation in <b>Touch</b> or <b>Latch</b> "
        "(in Logic: the track's automation menu). Play the song through once.",
        "Switch VoxAP to <b>READ</b> and the track's automation back to <b>Read</b>.",
        "Open the track's automation lane, choose <b>VoxAP › Ride</b>, and fix any word you want louder or "
        "softer by editing the curve, or by dragging the rider fader in Touch/Latch.",
    ]),
]

# ---------------------------------------------------------------- panel
story += [
    PageBreak(),
    P("The panel", h1),
    P("The faceplate is brushed metal with corner screws and engraved lettering, with "
      "<b>Humble Bexar Audio</b> at the top. Everything is drawn live, so it stays sharp at any size."),
    bullets([
        "<b>Graph</b> (last 10 seconds): grey fill is the incoming vocal, the pink dashes are the target, the teal "
        "line is the output, and the amber lane underneath shows the fader moves. Darker stretches are where "
        "VoxAP was holding (no vocal).",
        "<b>Rider fader:</b> where the fader is now, with the allowed range shaded. The stripe on its cap is amber "
        "in LIVE, red in WRITE and blue in READ.",
        "<b>Lamps:</b> VOCAL lights while VoxAP is riding. SIDECHAIN lights when music is arriving at the "
        "sidechain; it reads NO SIDECHAIN when none is connected.",
        "<b>Readouts:</b> IN, TARGET and OUT levels in dB, between the graph and the knobs.",
        "<b>Silver knobs</b> with a printed scale, a coloured arc showing the setting, and an amber readout.",
        "<b>Resizing:</b> drag the bottom-right corner. The panel scales from half to double size and keeps its "
        "proportions.",
    ]),
    P("Faceplate finishes", h2),
    P("Click one of the eight small round <b>FINISH</b> swatches at the <b>bottom left of the faceplate</b>. The "
      "selected swatch has an amber ring and its name is shown beside the row. Right-clicking the faceplate (or "
      "Control-clicking on a Mac) or clicking the <b>VOXAP</b> logo gives the same choices. The finish only changes the look. "
      "It is saved with your session, and the last finish you pick becomes the default for new copies of VoxAP."),
    table([
        ["Finish", "Surface", "Lettering", "Knob caps"],
        ["Silver (default)", "Brushed aluminium", "Black", "Aluminium"],
        ["Gunmetal Blue", "Brushed dark blued steel", "White", "Blued steel"],
        ["Burnt Orange", "Brushed burnt-orange metal", "White", "Bronze"],
        ["Vintage", "Brushed champagne brass with darker worn edges and a light patina", "Dark brown", "Brass"],
        ["Glacier Blue", "Brushed pale icy-blue metal", "Navy", "Frosted aluminium"],
        ["Pecan", "Brushed warm pecan-brown metal", "Cream", "Copper"],
        ["Polished Enamel Cream", "Smooth glossy cream enamel (not brushed)", "Dark brown", "Chrome"],
        ["Polished Enamel Black", "Smooth glossy black enamel (not brushed)", "Cream", "Chrome"],
    ], [1.55 * inch, W - 3.75 * inch, 1.0 * inch, 1.2 * inch]),
    Spacer(1, 8),
]
FINISH_SHOTS = [("silver.png", "Silver"), ("gunmetal-blue.png", "Gunmetal Blue"),
                ("burnt-orange.png", "Burnt Orange"), ("vintage.png", "Vintage"),
                ("glacier-blue.png", "Glacier Blue"), ("pecan.png", "Pecan"),
                ("enamel-cream.png", "Polished Enamel Cream"), ("enamel-black.png", "Polished Enamel Black")]
rows = []
for i in range(0, len(FINISH_SHOTS), 2):
    (fa, na), (fb, nb) = FINISH_SHOTS[i], FINISH_SHOTS[i + 1]
    rows += [[shot(fa, W / 2 - 6)[0], shot(fb, W / 2 - 6)[0]], [P(na, caption), P(nb, caption)]]
grid = Table(rows, colWidths=[W / 2, W / 2])
grid.setStyle(TableStyle([("ALIGN", (0, 0), (-1, -1), "CENTER"), ("LEFTPADDING", (0, 0), (-1, -1), 2),
                          ("RIGHTPADDING", (0, 0), (-1, -1), 2), ("TOPPADDING", (0, 0), (-1, -1), 0),
                          ("BOTTOMPADDING", (0, 0), (-1, -1), 0)]))
story += [grid]
story += [P("The default finish is stored in <font face='Courier'>~/Library/Application Support/Humble Bexar "
            "Audio/VoxAP.settings</font> on macOS and <font face='Courier'>%APPDATA%\\Humble Bexar Audio\\"
            "VoxAP.settings</font> on Windows.", small)]

story += [KeepTogether(shot("instructions.png", W * 0.8, "Built-in quick instructions (? INSTRUCTIONS)"))]

# ---------------------------------------------------------------- install
story += [
    PageBreak(),
    P("Installing", h1),
    P("System requirements", h2),
    table([
        ["System", "Requirements", "Formats"],
        ["macOS", "macOS 10.13 High Sierra or later: High Sierra, Mojave, Catalina, Big Sur, Monterey, Ventura, Sonoma, Sequoia, Tahoe and newer. Intel or Apple Silicon (native).", "AU, VST3, standalone app"],
        ["Windows", "Windows 10 or 11, 64-bit", "VST3, standalone app"],
        ["iPhone / iPad", "iOS / iPadOS 12 or later", "AUv3, standalone app"],
        ["All", "Mono or stereo tracks, 44.1 kHz to 192 kHz. Latency: 0 ms, or 10 ms with Lookahead.", ""],
    ], [1.1 * inch, W - 2.9 * inch, 1.8 * inch]),
    P("macOS", h2),
    steps([
        "Double-click <b>VoxAP-1.1.0-macOS.pkg</b>. If macOS says it can't be opened, Control-click it, choose "
        "<b>Open</b>, then <b>Open</b> again (or go to <b>System Settings › Privacy &amp; Security</b> and click "
        "<b>Open Anyway</b>).",
        "Follow the installer. <b>Customize</b> lets you choose the AU, the VST3 and the user guide.",
        "Restart your DAW.",
    ]),
    P("Installed to <font face='Courier'>/Library/Audio/Plug-Ins/Components/VoxAP.component</font>, "
      "<font face='Courier'>/Library/Audio/Plug-Ins/VST3/VoxAP.vst3</font> and "
      "<font face='Courier'>/Applications/Humble Bexar Audio/</font> (this guide).", small),
    P("Windows", h2),
    steps([
        "Run <b>VoxAP-1.1.0-Windows-Setup.exe</b>. If Windows SmartScreen appears, click <b>More info › Run "
        "anyway</b>.",
        "Follow the installer, then restart your DAW (or rescan plug-ins).",
    ]),
    P("Installed to <font face='Courier'>C:\\Program Files\\Common Files\\VST3\\VoxAP.vst3</font>; the "
      "standalone app and this guide go to <font face='Courier'>C:\\Program Files\\Humble Bexar Audio\\VoxAP\\"
      "</font>, with Start menu shortcuts.", small),
    P("iPhone and iPad", h2),
    P("Install VoxAP from TestFlight or the App Store (whichever link you were given), open it once, then add "
      "it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host: "
      "<b>Audio Units › Humble Bexar Audio › VoxAP</b>."),
    P("Loading VoxAP in your DAW", h2),
    table([
        ["DAW", "Where to find it"],
        ["Logic Pro", "Channel strip › Audio FX › Audio Units › Humble Bexar Audio › VoxAP. If it's missing: "
                      "Logic Pro › Settings › Plug-in Manager › select it › Reset &amp; Rescan Selection."],
        ["Ableton Live", "Browser › Plug-ins › VST3 › Humble Bexar Audio › VoxAP (turn on VST3 in Settings › "
                         "Plug-ins)."],
        ["Pro Tools", "Not supported (Pro Tools needs AAX)."],
        ["Cubase, Studio One, Reaper, FL Studio, Bitwig", "In the VST3 plug-in list under Humble Bexar Audio."],
        ["GarageBand (Mac)", "Plug-ins › Audio Units › Humble Bexar Audio › VoxAP."],
    ], [1.6 * inch, W - 1.6 * inch]),
]

# ---------------------------------------------------------------- sidechain
story += [
    P("Setting up the sidechain (Music Sens)", h1),
    bullets([
        "<b>Logic Pro:</b> in the VoxAP window header, choose your music bus (or an aux carrying the backing "
        "track) from the <b>Side Chain</b> menu.",
        "<b>Ableton Live:</b> open the device's sidechain section and choose the music track or bus as the "
        "<b>Audio From</b> source.",
        "<b>Cubase / Studio One / Reaper:</b> enable VoxAP's sidechain input, then send the music bus to it.",
    ]),
    P("Without a sidechain, Music Sens does nothing and the lamp reads <b>NO SIDECHAIN</b>."),
]

# ---------------------------------------------------------------- starting points
story += [
    P("Starting points", h1),
    table([
        ["Use", "Settings"],
        ["Lead vocal, pop", "Target −18, Range −6 / +6, Vocal Sens 50, Speed 40–50, Lookahead on."],
        ["Spoken word / podcast", "Target −20, Range −9 / +9, Vocal Sens 40, Speed 60–70 (slower moves sound "
                                  "more natural on speech)."],
        ["Live vocal with lots of bleed", "Vocal Sens 25–35 so the band in the mic isn't ridden up; Range ±4."],
        ["Sit the vocal in a dynamic mix", "Sidechain the music bus, Music Sens 40–60."],
        ["Before a compressor", "Let VoxAP even out phrase-to-phrase level first, so the compressor only has to "
                                "shape the peaks."],
    ], [1.9 * inch, W - 1.9 * inch]),
]

# ---------------------------------------------------------------- troubleshooting
story += [
    P("Troubleshooting", h1),
    table([
        ["Problem", "Try this"],
        ["Breaths and gaps get louder", "Lower VOCAL SENS. Check the VOCAL lamp goes out between phrases."],
        ["Soft phrases aren't brought up", "Raise VOCAL SENS, or raise RANGE HIGH."],
        ["The fader pumps on every word", "Raise SPEED (slower), or narrow the Range."],
        ["Loud words still poke out", "Turn on LOOKAHEAD, lower SPEED (faster), or widen RANGE LOW."],
        ["Music Sens has no effect", "Connect a sidechain from the music bus; the lamp must read SIDECHAIN and "
                                     "light while music plays."],
        ["WRITE records nothing", "Put the track's automation in Touch or Latch (not Read), and press play."],
        ["The fader won't move in READ", "There's no Ride automation yet; record a pass in WRITE first, or drag "
                                         "the fader with automation in Touch/Latch."],
        ["VoxAP isn't in my plug-in list", "Restart the DAW. In Logic use Plug-in Manager › Reset &amp; Rescan. "
                                           "In others, rescan VST3 plug-ins."],
        ["macOS won't open the installer", "Control-click it and choose Open, or use Privacy &amp; Security › "
                                           "Open Anyway."],
    ], [2.0 * inch, W - 2.0 * inch]),
]

# ---------------------------------------------------------------- uninstall + about
story += [
    P("Uninstalling", h1),
    bullets([
        "<b>macOS:</b> delete <font face='Courier'>VoxAP.component</font> from "
        "<font face='Courier'>/Library/Audio/Plug-Ins/Components</font>, "
        "<font face='Courier'>VoxAP.vst3</font> from <font face='Courier'>/Library/Audio/Plug-Ins/VST3</font>, "
        "and the guide from <font face='Courier'>/Applications/Humble Bexar Audio</font>.",
        "<b>Windows:</b> Settings › Apps › VoxAP › Uninstall.",
        "<b>iPhone / iPad:</b> delete the VoxAP app.",
    ]),
    P("About", h1),
    P(f"VoxAP {VERSION} by Humble Bexar Audio. \"Vocal Rider\" is a Waves product; VoxAP is an independent "
      "design that does the same kind of job and is not affiliated with Waves.", small),
]

doc = SimpleDocTemplate(OUT, pagesize=letter, leftMargin=0.8 * inch, rightMargin=0.8 * inch,
                        topMargin=0.75 * inch, bottomMargin=0.85 * inch,
                        title="VoxAP User Guide", author="Humble Bexar Audio", subject="VoxAP vocal autopilot")
doc.build(story, onFirstPage=on_first_page, onLaterPages=on_page)
print("wrote", OUT)
