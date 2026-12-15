# Tekent de figuren van Kalibratie_druksensoren.md in ../img.
#
# Gebruik (met matplotlib geinstalleerd):
#   python maak_figuren.py [map met de kalibratie-opnames]
# De map is die met de submappen 2026_06_16 en 2026_06_22 (Scoliose_Kalibraties/Metingen).
#
# De figuren komen uit echte kalibratie-opnames; de berekening staat in autocalib_port.py, een
# vertaling van gridautocalib.js (server_v8/src/crt_GridAutoCalib.h).

import os
import statistics
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, FancyBboxPatch

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import autocalib_port as ac

# De voorbeeldopnames (juni 2026) hebben trappen van ongeveer 2,7 kg en zijn beoordeeld met de
# regels van toen: 200 g tussen twee treden en geen eis aan de hoogte. Sinds 15 december 2026
# gebruikt de website 120 g en keurt ze trappen buiten 1200 tot 1800 g af (H7).
ac.PWL_STEP_THRESHOLD = 200
ac.STAIR_MIN_HEIGHT, ac.STAIR_MAX_HEIGHT = 0, 1e9

DATA_ROOT = sys.argv[1] if len(sys.argv) > 1 else r"D:\HuDev\Scoliose\Scoliose_Kalibraties\Metingen"
IMG_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "img")

REC_MAIN = r"2026_06_22\orig_meetserie_2026_06_22\recording_2026-06-22T13-14-45.json"
REC_H5 = r"2026_06_16\orig_meetserie_2026_06_16\recording_2026-06-16T12-29-04.json"
REC_H3 = r"2026_06_22\orig_meetserie_2026_06_22\recording_2026-06-22T12-15-38.json"
REPEAT_RUNS = ["12-15-38", "12-32-26", "13-14-45", "13-28-31", "13-40-31", "13-53-24"]
MODULE = 3
SENSOR_IDX = [119, 118, 117, 125, 126, 127]      # de zes aangesloten druksensoren, in drukvolgorde
EXAMPLE = 117

BLUE, ORANGE, AQUA = "#2a78d6", "#eb6834", "#1baf7a"
YELLOW, MAGENTA, GREEN = "#eda100", "#e87ba4", "#008300"
RED = "#d03b3b"
INK, INK2, MUTED, GRID, AXIS = "#0b0b0b", "#52514e", "#898781", "#e1e0d9", "#c3c2b7"
BAND = "#f0efec"

plt.rcParams.update({
    "font.family": ["Segoe UI", "DejaVu Sans"], "font.size": 10,
    "figure.facecolor": "white", "axes.facecolor": "white", "savefig.facecolor": "white",
    "axes.edgecolor": AXIS, "axes.labelcolor": INK2, "axes.titlesize": 10.5, "axes.titleweight": "bold",
    "axes.titlelocation": "left", "axes.titlecolor": INK, "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.7, "axes.axisbelow": True,
    "xtick.color": MUTED, "ytick.color": MUTED, "xtick.labelcolor": INK2, "ytick.labelcolor": INK2,
    "legend.frameon": False, "legend.fontsize": 9, "lines.linewidth": 1.6, "savefig.dpi": 160,
})


def nl(x, digits=0):
    """Getal met een Nederlandse decimale komma."""
    return ("%.*f" % (digits, x)).replace(".", ",")


def save(fig, name):
    path = os.path.join(IMG_DIR, name)
    fig.savefig(path, bbox_inches="tight", pad_inches=0.15)
    plt.close(fig)
    print("geschreven:", os.path.normpath(path))


def load(rel):
    frames, meta = ac.load_recording(os.path.join(DATA_ROOT, rel))
    return ac.module_tracks(frames, MODULE, meta)


def calibrate(tr, idx):
    return ac.calibrate_sensor(tr, idx, tr["lcScale"], tr["lcTare"])


def note(ax, text, xy, xytext, ha="left", va="center", color=INK2, arrow=True):
    ax.annotate(text, xy=xy, xytext=xytext, ha=ha, va=va, color=color, fontsize=9,
                arrowprops=dict(arrowstyle="-", color=MUTED, lw=0.8) if arrow else None)


# ---------------------------------------------------------------------------------------------
def fig01_overzicht():
    fig, ax = plt.subplots(figsize=(11.5, 5.9))
    ax.set_xlim(0, 117)
    ax.set_ylim(0, 60)
    ax.axis("off")

    def box(x, y, w, h, title, lines, color):
        ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.3,rounding_size=1.2",
                                    fc="white", ec=color, lw=1.6))
        ax.text(x + 1.5, y + h - 2.6, title, fontsize=10, fontweight="bold", color=INK, va="center")
        for i, line in enumerate(lines):
            ax.text(x + 1.5, y + h - 6.2 - 3.3 * i, line, fontsize=9, color=INK2, va="center")

    def arrow(x0, y0, x1, y1, label=None, lx=0.0, ly=0.0, ha="center"):
        ax.add_patch(FancyArrowPatch((x0, y0), (x1, y1), arrowstyle="-|>", mutation_scale=13,
                                     color=MUTED, lw=1.3))
        if label:
            ax.text((x0 + x1) / 2 + lx, (y0 + y1) / 2 + ly, label, fontsize=8.5, color=INK2, ha=ha, va="center")

    w = 33
    x1, x2, x3 = 1, 42, 83
    cols = [(x1, AQUA, "1  Referentie: de loadcell"),
            (x2, ORANGE, "2  Kalibratie van het sensorgrid"),
            (x3, BLUE, "3  Meting bij de patiënt")]
    for x, color, title in cols:
        ax.text(x, 58, title, fontsize=11.5, fontweight="bold", color=INK, va="center")
        ax.plot([x, x + w], [55.6, 55.6], color=color, lw=2.5, solid_capstyle="round")

    box(x1, 37, w, 16, "Tare en Calibrate", ["onbelast: nulpunt (tarra)", "bekend gewicht: schaal",
                                             "elk de mediaan van 1 s"], AQUA)
    box(x1, 15, w, 16, "Kracht in gram", ["gram = (ruw − tarra) / schaal", "lineair, twee punten"], AQUA)
    arrow(x1 + w / 2, 36.4, x1 + w / 2, 31.8)

    box(x2, 37, w, 16, "Kalibratie-opname", ["3D-printer drukt per druksensor", "een trap van 11 treden;",
                                             "de loadcell meet de kracht mee"], ORANGE)
    box(x2, 15, w, 16, "Herkalibreer druksensoren", ["trap zoeken, nulpunt, treden,", "mediaan per trede, controles,",
                                                     "heen- en terugweg middelen"], ORANGE)
    box(x2, 1, w, 8.5, "6 knopen per druksensor", ["ruwe waarde → gram, op de SD-kaart"], ORANGE)
    arrow(x2 + w / 2, 36.4, x2 + w / 2, 31.8)
    arrow(x2 + w / 2, 14.4, x2 + w / 2, 10.3)

    box(x3, 37, w, 16, "Meting Voorbereiden", ["onbelast: offset per druksensor", "(gemiddelde van 1 s)",
                                               "en tarra van de loadcell"], BLUE)
    box(x3, 15, w, 16, "Omrekenen per meetwaarde", ["nulpunt verschuiven naar dat", "van de kalibratie, daarna lineair",
                                                    "interpoleren tussen de knopen"], BLUE)
    box(x3, 1, w, 8.5, "Kracht in gram per druksensor", ["getoond op de website"], BLUE)
    arrow(x3 + w / 2, 36.4, x3 + w / 2, 31.8)
    arrow(x3 + w / 2, 14.4, x3 + w / 2, 10.3)

    arrow(x1 + w + 0.8, 23, x2 - 0.8, 23)
    ax.text((x1 + w + x2) / 2, 25.8, "gram", fontsize=8.5, color=INK2, ha="center", va="center")
    arrow(x2 + w + 0.8, 5.2, x3 - 0.8, 19)
    ax.text((x2 + w + x3) / 2 + 0.4, 2.8, "knopen", fontsize=8.5, color=INK2, ha="center", va="center")
    save(fig, "01_overzicht_keten.png")


# ---------------------------------------------------------------------------------------------
def fig02_loadcell(tr):
    tare, scale = tr["lcTare"], tr["lcScale"]
    known = 1019.0                      # "lcKnown" in de meta van de opname
    raw_known = tare + scale * known
    fig, ax = plt.subplots(figsize=(7.2, 4.3))
    xs = [tare + scale * g for g in (-200, 3000)]
    ax.plot(xs, [-200, 3000], color=AQUA, lw=2)
    ax.plot([tare, raw_known], [0, known], "o", color=AQUA, ms=8, mec="white", mew=1.5, zorder=3)
    note(ax, "Tare: onbelast\nruw %s → 0 g" % nl(tare), (tare, 0), (tare - 20000, 760), ha="center")
    note(ax, "Calibrate: bekend gewicht\nruw %s → %s g" % (nl(raw_known), nl(known)),
         (raw_known, known), (raw_known - 120000, known - 520), ha="center")
    ax.text(0.97, 0.95, "gram = (ruw − tarra) / schaal\ntarra = %s    schaal = %s per gram" % (nl(tare), nl(scale, 1)),
            transform=ax.transAxes, va="top", ha="right", color=INK, fontsize=9.5)
    ax.set_xlabel("ruwe waarde van de loadcell (HX711)")
    ax.set_ylabel("kracht (g)")
    ax.set_title("De loadcell: een rechte lijn door twee punten")
    ax.xaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: nl(v / 1000) + "k" if v else "0"))
    ax.set_ylim(-250, 3050)
    save(fig, "02_loadcell_tweepunts.png")


# ---------------------------------------------------------------------------------------------
def fig03_opname(tr, results):
    n = len(tr["values"])
    c = results[EXAMPLE]
    fig, (a1, a2) = plt.subplots(2, 1, figsize=(11, 5.6), sharex=True, gridspec_kw=dict(hspace=0.16))
    for ax in (a1, a2):
        ax.axvspan(c["range"][0], c["range"][1], color=BAND, lw=0)
    a1.plot(range(n), tr["force"], color=AQUA, lw=1.2)
    a1.set_ylabel("kracht loadcell (g)")
    a1.set_title("Eén kalibratie-opname: de printer drukt na elkaar op zes druksensoren")
    for idx in SENSOR_IDX:
        r = results[idx]["range"]
        a1.text((r[0] + r[1]) / 2, 2930, "druksensor %d" % idx, ha="center", va="bottom", fontsize=8.5,
                color=INK if idx == EXAMPLE else MUTED, fontweight="bold" if idx == EXAMPLE else "normal")
    a1.set_ylim(-150, 3250)
    for idx in SENSOR_IDX:
        if idx != EXAMPLE:
            a2.plot(range(n), [v[idx] for v in tr["values"]], color=AXIS, lw=1.0)
    a2.plot(range(n), [v[EXAMPLE] for v in tr["values"]], color=BLUE, lw=1.3)
    a2.plot([], [], color=AXIS, lw=1.0, label="de vijf andere druksensoren")
    a2.plot([], [], color=BLUE, lw=1.3, label="druksensor %d" % EXAMPLE)
    a2.legend(loc="upper right", ncol=2, bbox_to_anchor=(1.0, 1.13))
    a2.set_ylabel("ruwe sensorwaarde")
    a2.set_xlabel("meting (frame, ongeveer 10 per seconde)")
    a2.set_ylim(-3000, 66000)
    a2.text((c["range"][0] + c["range"][1]) / 2, 61000, "gevonden trap van druksensor %d" % EXAMPLE,
            ha="center", va="center", fontsize=8.5, color=INK2)
    save(fig, "03_opname_zes_trappen.png")


# ---------------------------------------------------------------------------------------------
def fig04_episode(tr, c):
    n = len(tr["values"])
    info = c["range_info"]
    start, end = c["range"]
    core0, core1 = info["core"]
    s_smooth = ac.moving_median(c["sensor_full"], ac.SMOOTH_WINDOW)
    lc_smooth = ac.moving_median(tr["lcRange"], ac.SMOOTH_WINDOW)
    edge_thr = info["baseline"] + ac.SENSOR_EDGE_FRACTION * (info["peak"] - info["baseline"])
    fig, axes = plt.subplots(2, 2, figsize=(11, 5.8), sharex="col", gridspec_kw=dict(hspace=0.14, wspace=0.16))
    wins = [(start - 55, start + 75, "Begin van de trap", start, core0),
            (end - 75, end + 55, "Einde van de trap", end, core1)]
    for col, (x0, x1, title, edge, core) in enumerate(wins):
        xs = range(max(0, x0), min(n, x1))
        a_s, a_f = axes[0][col], axes[1][col]
        a_s.plot(xs, [s_smooth[i] for i in xs], color=BLUE, marker="o", ms=2.5, lw=1.2)
        a_s.axhline(info["on_thr"], color=ORANGE, lw=1.1, ls="--")
        a_s.axhline(edge_thr, color=MUTED, lw=1.0, ls=":")
        a_s.axvline(core, color=ORANGE, lw=1.1)
        a_s.set_ylim(-400, 7500)
        a_s.set_title(title)
        a_f.plot(xs, [lc_smooth[i] for i in xs], color=AQUA, marker="o", ms=2.5, lw=1.2)
        a_f.axhline(info["rest_thr"], color=MUTED, lw=1.0, ls=":")
        a_f.set_ylim(-60, 760)
        a_f.set_xlabel("meting (frame)")
        for ax in (a_s, a_f):
            ax.axvline(edge, color=INK, lw=1.3)
            if col == 0:
                ax.axvspan(edge, x1, color=BAND, lw=0, zorder=0)
            else:
                ax.axvspan(x0, edge, color=BAND, lw=0, zorder=0)
            ax.set_xlim(x0, x1)
    axes[0][0].set_ylabel("ruwe sensorwaarde\n(mediaan van 5)")
    axes[1][0].set_ylabel("kracht loadcell (g)\n(gladgestreken)")
    a = axes[0][0]
    note(a, "drempel: 5%% van de uitslag\n(%s ruw)" % nl(info["on_thr"]), (start + 60, info["on_thr"]),
         (start + 40, 5600), ha="center")
    note(a, "eerste meting\nboven de drempel", (core0, 6600), (core0 - 6, 6600), ha="right")
    note(a, "2%-grens", (start - 40, edge_thr), (start - 40, 2000), ha="center")
    a = axes[1][0]
    a.text(start - 3, 690, "begin: het dal in de kracht", ha="right", va="center", fontsize=9, color=INK2)
    note(a, "rustniveau + 50 g", (start + 60, info["rest_thr"]), (start + 55, 260), ha="center")
    a = axes[1][1]
    a.text(end + 3, 690, "einde: het dal in de kracht", ha="left", va="center", fontsize=9, color=INK2)
    a = axes[0][1]
    note(a, "laatste meting\nboven de drempel", (core1, 6600), (core1 + 6, 6600), ha="left")
    fig.suptitle("Waar begint en eindigt de trap van druksensor %d?" % EXAMPLE, x=0.125, ha="left",
                 fontsize=11.5, fontweight="bold", color=INK, y=0.97)
    save(fig, "04_episode_detectie.png")


# ---------------------------------------------------------------------------------------------
def fig05_nultrede(c):
    n = len(c["sensor"])
    L = ac.LEAD_FRAMES
    tg = c["tarra_groups"]
    f_med = [ac.median_over(c["force_u"], g) for g in tg]
    s_med = [ac.median_over(c["sensor"], g) for g in tg]
    t_f, t_s = c["tarra_force"], c["tarra_sensor"]
    fig, axes = plt.subplots(2, 2, figsize=(11, 5.6), sharex="col", gridspec_kw=dict(hspace=0.14, wspace=0.16))
    wins = [(0, 115, "Begin: nul-trede vóór het drukken", 0), (n - 115, n, "Einde: nul-trede na het drukken", 1)]
    for col, (x0, x1, title, gi) in enumerate(wins):
        xs = range(x0, x1)
        a_f, a_s = axes[0][col], axes[1][col]
        lead = (0, L - 1) if col == 0 else (n - L, n - 1)
        for ax in (a_f, a_s):
            ax.axvspan(lead[0] - 0.5, lead[1] + 0.5, color=BAND, lw=0, zorder=0)
            ax.set_xlim(x0 - 1, x1)
        a_f.plot(xs, [c["force_u"][i] for i in xs], color=AQUA, lw=1.2, marker="o", ms=2.5)
        a_f.plot(tg[gi], [c["force_u"][i] for i in tg[gi]], "o", color=ORANGE, ms=3.5, zorder=3)
        a_f.axhline(t_f, color=INK, lw=1.1, ls="--")
        a_f.set_ylim(-45, 135)
        a_f.set_title(title)
        a_s.plot(xs, [c["sensor"][i] for i in xs], color=BLUE, lw=1.2, marker="o", ms=2.5)
        a_s.plot(tg[gi], [c["sensor"][i] for i in tg[gi]], "o", color=ORANGE, ms=3.5, zorder=3)
        a_s.axhline(t_s, color=INK, lw=1.1, ls="--")
        a_s.set_ylim(-150, 1900)
        a_s.set_xlabel("meting binnen de uitgeknipte trap (frame)")
        mid = (lead[0] + lead[1]) / 2
        a_f.text(mid, 118, "50 kopieën van de\n%s meting" % ("eerste" if col == 0 else "laatste"),
                 ha="center", va="center", fontsize=8.5, color=INK2)
        a_f.text(mid, f_med[gi] + (22 if col == 0 else 24), "mediaan %s g" % nl(f_med[gi], 1), ha="center",
                 va="center", fontsize=9, color=INK)
        a_s.text(mid, s_med[gi] + 260, "mediaan %s ruw" % nl(s_med[gi]), ha="center", va="center",
                 fontsize=9, color=INK)
    axes[0][0].set_ylabel("kracht loadcell (g),\nvóór de nulstelling")
    axes[1][0].set_ylabel("ruwe sensorwaarde")
    axes[0][0].plot([], [], "o", color=ORANGE, ms=3.5, label="metingen van de nul-trede")
    axes[0][0].plot([], [], color=INK, lw=1.1, ls="--", label="nulpunt = gemiddelde van de twee medianen")
    axes[0][0].legend(loc="upper left", bbox_to_anchor=(0.0, 1.32), ncol=2)
    note(axes[0][0], "nulpunt kracht: %s g\ndit wordt 0 g" % nl(t_f, 1), (95, t_f), (85, 55), ha="center")
    note(axes[1][0], "nulpunt sensor: %s ruw\n= knoop 0 van de curve" % nl(t_s, 1), (95, t_s), (85, 900),
         ha="center")
    save(fig, "05_nultrede_tarra.png")


# ---------------------------------------------------------------------------------------------
TREAD_NAMES = ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"]


def fig06_treden(c):
    n = len(c["sensor"])
    ti = c["tread_info"]
    groups = c["groups"]
    xs = range(n)
    fig, (a1, a2, a3) = plt.subplots(3, 1, figsize=(11, 8.8), sharex=True,
                                     gridspec_kw=dict(hspace=0.3, height_ratios=[3, 1.7, 3]))
    for g in groups:
        for ax in (a1, a2, a3):
            ax.axvspan(min(g) - 0.5, max(g) + 0.5, color=BAND, lw=0, zorder=0)
    a1.plot(xs, c["force_t"], color=AQUA, lw=1.0, alpha=0.55, label="kracht per meting")
    a1.plot(xs, ti["smooth"], color=AQUA, lw=2.0, label="gladgestreken (Hamming, 50 metingen)")
    for j, g in enumerate(groups):
        a1.plot([min(g), max(g)], [c["F"][j]] * 2, color=INK, lw=2.0, solid_capstyle="butt")
        a1.text((min(g) + max(g)) / 2, c["F"][j] + 130, "trede %s\n%s g" % (TREAD_NAMES[j], nl(c["F"][j])),
                ha="center", va="bottom", fontsize=8.5, color=INK)
    a1.plot([], [], color=INK, lw=2.0, label="mediaan van de trede")
    a1.legend(loc="upper left", ncol=3, bbox_to_anchor=(0.0, 1.17))
    a1.set_ylabel("kracht (g)")
    a1.set_ylim(-200, 3400)

    floor = 0.002                     # de kopieën aan begin en eind hebben helling 0: onderaan getekend
    slope = [max(s, floor) for s in ti["slope"]]
    a2.plot(xs, slope, color=MUTED, lw=1.0, label="helling van de gladgestreken kracht")
    a2.plot(ti["flat"], [slope[i] for i in ti["flat"]], "o", color=ORANGE, ms=2.4,
            label="de 40% vlakste metingen: alleen deze tellen mee")
    a2.axhline(ti["slope_limit"], color=ORANGE, lw=1.0, ls="--")
    a2.set_yscale("log")
    a2.set_ylim(floor * 0.7, 60)
    a2.set_yticks([0.01, 0.1, 1, 10])
    a2.set_yticklabels(["0,01", "0,1", "1", "10"])
    a2.minorticks_off()
    a2.set_ylabel("helling\n(g per meting)")
    a2.legend(loc="upper left", ncol=2, bbox_to_anchor=(0.0, 1.3))
    a2.text(n - 2, ti["slope_limit"] * 1.35, "grens bij deze trap: %s g per meting" % nl(ti["slope_limit"], 2),
            ha="right", va="bottom", fontsize=8.5, color=INK2,
            bbox=dict(fc="white", ec="none", pad=1.5, alpha=0.85))

    a3.plot(xs, c["sensor"], color=BLUE, lw=1.2, label="ruwe sensorwaarde per meting")
    for j, g in enumerate(groups):
        a3.plot([min(g), max(g)], [c["S"][j]] * 2, color=INK, lw=2.0, solid_capstyle="butt")
        a3.text((min(g) + max(g)) / 2, c["S"][j] + 2600, nl(c["S"][j]), ha="center", va="bottom",
                fontsize=8.5, color=INK)
    a3.plot([], [], color=INK, lw=2.0, label="mediaan over dezelfde metingen")
    a3.legend(loc="upper left", ncol=2, bbox_to_anchor=(0.0, 1.17))
    a3.set_ylabel("ruwe sensorwaarde")
    a3.set_ylim(-3000, 66000)
    a3.set_xlabel("meting binnen de uitgeknipte trap (frame)")
    a3.set_xlim(-5, n + 4)
    save(fig, "06_treden_detectie.png")


# ---------------------------------------------------------------------------------------------
def fig07_mediaan(c, j=2):
    g = c["groups"][j]
    sel = set(g)
    a, b = min(g), max(g)
    x0, x1 = a - 22, b + 26
    xs = list(range(x0, x1 + 1))
    span_f = c["force_t"][a:b + 1]
    span_s = c["sensor"][a:b + 1]
    lim_f, lim_s = ac.TOL * c["dF"], ac.TOL * c["dS"]
    fig, (a1, a2) = plt.subplots(2, 1, figsize=(10, 6.9), sharex=True, gridspec_kw=dict(hspace=0.36))
    rows = [(a1, c["force_t"], c["F"][j], span_f, c["force_spread"][j], lim_f, AQUA, "kracht (g)", "g", 75),
            (a2, c["sensor"], c["S"][j], span_s, c["sensor_spread"][j], lim_s, BLUE, "ruwe sensorwaarde", "ruw", 2400)]
    for ax, series, med, span, spread, lim, color, ylabel, unit, half in rows:
        p10, p90 = ac.percentile_linear(span, 0.1), ac.percentile_linear(span, 0.9)
        ax.axvspan(a - 0.5, b + 0.5, color=BAND, lw=0, zorder=0)
        ax.fill_between([a - 0.5, b + 0.5], p10, p90, color=color, alpha=0.2, lw=0,
                        label="p10 tot p90 van de hele trede: %s %s breed (toegestaan: %s)" % (
                            nl(spread, 1 if unit == "g" else 0), unit, nl(lim)))
        ax.plot(xs, [series[i] for i in xs], color=color, lw=0.9, marker="o", ms=3.6, mfc="white", mew=0.9,
                label="meting die niet meetelt")
        ax.plot(sorted(sel), [series[i] for i in sorted(sel)], "o", color=color, ms=4.4,
                label="meting die meetelt (vlak)")
        ax.plot([a - 0.5, b + 0.5], [med, med], color=INK, lw=2.0, label="mediaan: %s %s" % (nl(med, 1), unit))
        ax.set_ylim(med - half, med + half)
        ax.set_ylabel(ylabel)
        ax.legend(loc="upper left", ncol=2, bbox_to_anchor=(0.0, 1.34))
    out = [i for i in range(a, b + 1) if c["force_t"][i] < c["F"][j] - 300]
    if out:
        lo = c["F"][j] - 75
        a1.annotate("uitschieter: %d metingen op %s g\n(storing van de loadcell, buiten beeld)" % (
                        len(out), nl(c["force_t"][out[0]])),
                    xy=(out[0] + 0.5, lo + 2), xytext=(out[0] + 9, lo + 28), ha="left", va="center", fontsize=9,
                    color=INK2, arrowprops=dict(arrowstyle="-|>", color=MUTED, lw=0.9))
    a2.set_xlabel("meting binnen de uitgeknipte trap (frame)")
    a2.set_xlim(x0, x1)
    fig.suptitle("Trede %d van druksensor %d: één waarde per trede" % (j, EXAMPLE), x=0.125, ha="left",
                 fontsize=11.5, fontweight="bold", color=INK, y=1.02)
    save(fig, "07_mediaan_binnen_trede.png")
    print("  trede %d: %d van %d metingen tellen mee; uitschieters op frames %s" % (j, len(g), b - a + 1, out))


# ---------------------------------------------------------------------------------------------
def fig08_afkeur(cases):
    fig, axes = plt.subplots(2, 2, figsize=(11.5, 6.4), sharex="col", gridspec_kw=dict(hspace=0.14, wspace=0.18))
    for col, (c, title, bad) in enumerate(cases):
        n = len(c["sensor"])
        a_f, a_s = axes[0][col], axes[1][col]
        xs = range(n)
        a_f.plot(xs, c["force_t"], color=AQUA, lw=1.3)
        a_s.plot(xs, c["sensor"], color=BLUE, lw=1.3)
        for j, g in enumerate(c["groups"]):
            flagged = j in bad
            for ax, vals in ((a_f, c["F"]), (a_s, c["S"])):
                ax.axvspan(min(g) - 0.5, max(g) + 0.5, color="#f7d9d9" if flagged else BAND, lw=0, zorder=0)
                ax.plot([min(g), max(g)], [vals[j]] * 2, color=RED if flagged else INK, lw=2.0,
                        solid_capstyle="butt")
            a_f.text((min(g) + max(g)) / 2, c["F"][j] + 110, str(j), ha="center", va="bottom", fontsize=8.5,
                     color=INK, fontweight="bold" if flagged else "normal")
        a_f.set_title(title, fontsize=10)
        a_f.set_ylim(-200, 3300)
        a_s.set_ylim(-2000, max(c["sensor"]) * 1.15)
        a_s.set_xlabel("meting binnen de uitgeknipte trap (frame)")
    axes[0][0].set_ylabel("kracht (g)")
    axes[1][0].set_ylabel("ruwe sensorwaarde")
    save(fig, "08_controles_afkeur.png")


# ---------------------------------------------------------------------------------------------
def fig09_knopen(c):
    F, S, kn = c["F"], c["S"], c["knots"]
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(11.5, 5.2), gridspec_kw=dict(wspace=0.2, width_ratios=[1.25, 1]))
    for ax in (a1, a2):
        ax.plot(c["sensor"], c["force_t"], color=AXIS, lw=0.9, zorder=1)
        ax.plot([k[0] for k in kn], [k[1] for k in kn], color=ORANGE, lw=1.8, zorder=2)
        ax.plot(S[1:5], F[1:5], "^", color=BLUE, ms=8, mec="white", mew=1.2, zorder=3)
        ax.plot(S[6:10], F[6:10], "v", color=AQUA, ms=8, mec="white", mew=1.2, zorder=3)
        ax.plot([S[0], S[10]], [F[0], F[10]], "s", color=MUTED, ms=6, mec="white", mew=1.0, zorder=3)
        ax.plot([S[5]], [F[5]], "D", color=MUTED, ms=6.5, mec="white", mew=1.0, zorder=3)
        ax.plot([k[0] for k in kn], [k[1] for k in kn], "o", color=ORANGE, ms=6.5, mec="white", mew=1.2, zorder=4)
        ax.set_xlabel("ruwe sensorwaarde")
    a1.plot([], [], color=AXIS, lw=0.9, label="alle metingen van de trap")
    a1.plot([], [], "^", color=BLUE, ms=8, label="trede op de heenweg (1 t/m 4)")
    a1.plot([], [], "v", color=AQUA, ms=8, label="trede op de terugweg (6 t/m 9)")
    a1.plot([], [], "s", color=MUTED, ms=6, label="nul-treden (0 en 10) en top (5)")
    a1.plot([], [], "o-", color=ORANGE, ms=6.5, lw=1.8, label="knoop = gemiddelde van heen en terug")
    a1.legend(loc="upper left")
    a1.set_ylabel("kracht (g)")
    a1.set_title("De zes knopen van druksensor %d" % EXAMPLE)
    a1.set_xlim(-2500, 57000)
    a1.set_ylim(-150, 2900)
    j = 1
    a2.set_xlim(S[j] - 2300, S[10 - j] + 2500)
    a2.set_ylim(F[10 - j] - 160, F[j] + 150)
    a2.set_title("Ingezoomd op niveau 1: heen en terug verschillen")
    note(a2, "heenweg (trede 1)\n%s ruw bij %s g" % (nl(S[j]), nl(F[j])), (S[j], F[j]), (S[j] - 400, F[j] + 95),
         ha="center")
    note(a2, "terugweg (trede 9)\n%s ruw bij %s g" % (nl(S[10 - j]), nl(F[10 - j])), (S[10 - j], F[10 - j]),
         (S[10 - j] + 600, F[10 - j] - 105), ha="center")
    note(a2, "knoop 1\n%s ruw → %s g" % (nl(kn[1][0]), nl(kn[1][1])), kn[1], (kn[1][0] + 2000, kn[1][1] - 40),
         ha="center")
    glitch = [i for i in range(len(c["force_t"])) if 5000 < c["sensor"][i] and c["force_t"][i] < 200]
    if glitch:
        i = glitch[0]
        note(a1, "storing van de loadcell\n(%d metingen)" % len(glitch), (c["sensor"][i], c["force_t"][i] + 60),
             (c["sensor"][i] + 4500, c["force_t"][i] + 120), ha="left")
    save(fig, "09_knopen_op_en_neer.png")
    # hysterese in gram, gecorrigeerd voor het krachtverschil tussen heen- en terugweg
    width = [(ac.pwl_lookup(S[10 - j], kn) - F[10 - j]) - (ac.pwl_lookup(S[j], kn) - F[j]) for j in range(1, 5)]
    print("  hysterese-breedte voorbeeld (g), niveau 1..4:", ["%.0f" % w for w in width])


# ---------------------------------------------------------------------------------------------
def fig10_curve(results):
    kn = results[EXAMPLE]["knots"]
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(11.5, 5.0), gridspec_kw=dict(wspace=0.22, width_ratios=[1.2, 1]))
    x_hi = 62000
    a1.plot([k[0] for k in kn], [k[1] for k in kn], color=ORANGE, lw=2.0, label="lineair tussen de knopen")
    a1.plot([kn[-1][0], x_hi], [kn[-1][1], ac.pwl_lookup(x_hi, kn)], color=ORANGE, lw=2.0, ls=(0, (4, 3)),
            label="doorgetrokken buiten de knopen")
    a1.plot([-3000, kn[0][0]], [ac.pwl_lookup(-3000, kn), kn[0][1]], color=ORANGE, lw=2.0, ls=(0, (4, 3)))
    a1.plot([k[0] for k in kn], [k[1] for k in kn], "o", color=ORANGE, ms=7.5, mec="white", mew=1.3, zorder=3,
            label="knoop (gemeten)")
    for i, (x, y) in enumerate(kn):
        a1.text(x + 1500, y - 60, "knoop %d\n%s → %s g" % (i, nl(x), nl(abs(y))), fontsize=8.5, color=INK,
                va="top", ha="left")
    a1.legend(loc="upper left")
    a1.set_xlim(-3500, 70000)
    a1.set_ylim(-420, 3350)
    a1.set_xlabel("ruwe sensorwaarde")
    a1.set_ylabel("kracht (g)")
    a1.set_title("De kalibratiecurve van druksensor %d" % EXAMPLE)

    colors = [BLUE, ORANGE, AQUA, YELLOW, MAGENTA, GREEN]
    markers = ["o", "s", "^", "D", "v", "P"]
    for idx, color, mk in zip(SENSOR_IDX, colors, markers):
        k = results[idx]["knots"]
        a2.plot([p[0] for p in k], [p[1] for p in k], color=color, lw=1.5, marker=mk, ms=5, mec="white", mew=0.8,
                label="druksensor %d" % idx)
    a2.legend(loc="upper left")
    a2.set_xlim(-2000, 63000)
    a2.set_ylim(-150, 3350)
    a2.set_xlabel("ruwe sensorwaarde")
    a2.set_title("Elke druksensor zijn eigen curve")
    save(fig, "10_kalibratiecurve.png")


# ---------------------------------------------------------------------------------------------
def fig11_offset(c):
    kn = c["knots"]
    cal_zero = kn[0][0]
    offset = 1500.0                 # rekenvoorbeeld: het nulpunt is sinds de kalibratie verschoven
    raw = 20000.0
    shift = cal_zero - offset
    g_with = ac.pwl_lookup(raw + shift, kn)
    g_without = ac.pwl_lookup(raw, kn)
    fig, ax = plt.subplots(figsize=(8.6, 5.0))
    xs = [k[0] for k in kn]
    ys = [k[1] for k in kn]
    ax.plot(xs, ys, color=MUTED, lw=1.6, ls=(0, (4, 3)), marker="o", ms=5, mec="white", mew=1.0,
            label="curve zoals gekalibreerd (nulpunt bij %s ruw)" % nl(cal_zero))
    ax.plot([x - shift for x in xs], ys, color=BLUE, lw=2.0, marker="o", ms=6, mec="white", mew=1.2,
            label="dezelfde curve, verschoven naar het gemeten nulpunt (%s ruw)" % nl(offset))
    ax.plot([raw, raw], [-200, g_without], color=AXIS, lw=1.0)
    ax.plot([raw], [g_with], "o", color=BLUE, ms=9, mec="white", mew=1.5, zorder=4)
    ax.plot([raw], [g_without], "o", color=MUTED, ms=8, mec="white", mew=1.5, zorder=4)
    note(ax, "met compensatie: %s g" % nl(g_with), (raw, g_with), (raw + 1500, g_with - 110), ha="left")
    note(ax, "zonder: %s g" % nl(g_without), (raw, g_without), (raw - 1500, g_without + 120), ha="right")
    ax.text(raw + 350, -120, "meetwaarde: %s ruw" % nl(raw), ha="left", va="center", fontsize=9, color=INK2)
    ax.annotate("", xy=(offset, 0), xytext=(cal_zero, 0),
                arrowprops=dict(arrowstyle="-|>", color=INK, lw=1.3, mutation_scale=12))
    ax.text(offset + 500, -120, "nulpunt verschoven: %s ruw" % nl(offset - cal_zero), ha="left", va="center",
            fontsize=9, color=INK2)
    ax.legend(loc="upper left")
    ax.set_xlim(-1500, 27000)
    ax.set_ylim(-200, 1750)
    ax.set_xlabel("ruwe sensorwaarde")
    ax.set_ylabel("kracht (g)")
    ax.set_title("Rekenvoorbeeld: een verschoven nulpunt compenseren")
    save(fig, "11_offset_compensatie.png")
    print("  offsetvoorbeeld: met %.1f g, zonder %.1f g" % (g_with, g_without))


# ---------------------------------------------------------------------------------------------
def fig12_herhaling():
    per_run = {}
    for r in REPEAT_RUNS:
        tr = load(r"2026_06_22\orig_meetserie_2026_06_22\recording_2026-06-22T%s.json" % r)
        for idx in SENSOR_IDX:
            per_run[(r, idx)] = calibrate(tr, idx)
    show = 126
    fig, (a1, a2) = plt.subplots(1, 2, figsize=(11.5, 5.0), gridspec_kw=dict(wspace=0.22))
    for r in REPEAT_RUNS:
        c = per_run[(r, show)]
        if c["status"] == "ok":
            a1.plot([k[0] for k in c["knots"]], [k[1] for k in c["knots"]], color=BLUE, lw=1.0, marker="o", ms=4.5,
                    mec="white", mew=0.8, alpha=0.85)
    n_show = sum(1 for r in REPEAT_RUNS if per_run[(r, show)]["status"] == "ok")
    a1.set_xlabel("ruwe sensorwaarde")
    a1.set_ylabel("kracht (g)")
    a1.set_title("Druksensor %d: %d opnames op één dag" % (show, n_show))
    a1.set_xlim(-2000, 63000)
    a1.set_ylim(-150, 3000)

    devs_all = []
    hyst_all = []
    for idx in SENSOR_IDX:
        ok = [per_run[(r, idx)] for r in REPEAT_RUNS if per_run[(r, idx)]["status"] == "ok"]
        if len(ok) < 2:
            continue
        hi = min(c["knots"][-1][0] for c in ok)
        grid = [hi * i / 60.0 for i in range(61)]
        curves = [[ac.pwl_lookup(x, c["knots"]) for x in grid] for c in ok]
        mean = [sum(col) / len(col) for col in zip(*curves)]
        for cur in curves:
            dev = [v - m for v, m in zip(cur, mean)]
            a2.plot(mean, dev, color=BLUE, lw=0.9, alpha=0.55)
            devs_all += [abs(d) for d, m in zip(dev, mean) if m > 100]
        for c in ok:
            F, S, kn = c["F"], c["S"], c["knots"]
            hyst_all += [(ac.pwl_lookup(S[10 - j], kn) - F[10 - j]) - (ac.pwl_lookup(S[j], kn) - F[j])
                         for j in range(1, 5)]
    a2.axhline(0, color=INK, lw=1.0)
    a2.set_xlabel("kracht volgens de gemiddelde curve van die druksensor (g)")
    a2.set_ylabel("afwijking van die gemiddelde curve (g)")
    a2.set_title("Alle zes druksensoren: verschil tussen de opnames")
    a2.set_ylim(-200, 200)
    a2.set_xlim(0, 2750)
    save(fig, "12_herhaling_zes_opnames.png")
    devs_all.sort()
    n_curves = sum(1 for k, c in per_run.items() if c["status"] == "ok")
    print("  herhaling: %d curves ok van %d; |afwijking| mediaan %.0f g, p90 %.0f g, p95 %.0f g, max %.0f g" % (
        n_curves, len(per_run), statistics.median(devs_all), devs_all[int(0.9 * len(devs_all))],
        devs_all[int(0.95 * len(devs_all))], devs_all[-1]))
    hs = sorted(hyst_all)
    print("  hysterese-breedte (g) over %d niveaus: mediaan %.0f, p10 %.0f, p90 %.0f, min %.0f, max %.0f" % (
        len(hs), statistics.median(hs), hs[int(0.1 * len(hs))], hs[int(0.9 * len(hs))], hs[0], hs[-1]))


# ---------------------------------------------------------------------------------------------
def main():
    os.makedirs(IMG_DIR, exist_ok=True)
    tr = load(REC_MAIN)
    results = {idx: calibrate(tr, idx) for idx in SENSOR_IDX}
    c = results[EXAMPLE]
    print("voorbeeld: druksensor %d, status %s, trap %s, knopen %s" % (EXAMPLE, c["status"], c["range"], c["knots"]))
    print("  treden kracht:", ["%.1f" % v for v in c["F"]])
    print("  treden sensor:", ["%.1f" % v for v in c["S"]])
    print("  tarra kracht %.2f g, tarra sensor %.2f ruw, D_F %.1f, D_S %.1f" % (
        c["tarra_force"], c["tarra_sensor"], c["dF"], c["dS"]))
    fig01_overzicht()
    fig02_loadcell(tr)
    fig03_opname(tr, results)
    fig04_episode(tr, c)
    fig05_nultrede(c)
    fig06_treden(c)
    fig07_mediaan(c)
    h5 = calibrate(load(REC_H5), 127)
    h3 = calibrate(load(REC_H3), 118)
    print("  afkeur 1:", h5["violations"], "| afkeur 2:", h3["violations"])
    print("  afkeur 2 treden kracht:", ["%.0f" % v for v in h3["F"]])
    fig08_afkeur([(h5, "Afgekeurd op H5: trede 3 is onrustig\n(de sensorwaarde schommelt te veel)", {3}),
                  (h3, "Afgekeurd op H3 en H4: door een storing van de\nloadcell klopt de mediaan van trede 4 niet", {4})])
    fig09_knopen(c)
    fig10_curve(results)
    fig11_offset(c)
    fig12_herhaling()


if __name__ == "__main__":
    main()
