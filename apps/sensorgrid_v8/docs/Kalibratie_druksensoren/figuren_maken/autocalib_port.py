# Python-vertaling van de rekenkern van "Herkalibreer druksensoren"
# (gridautocalib.js in server_v8/src/crt_GridAutoCalib.h), alleen bedoeld om de figuren van
# Kalibratie_druksensoren.md te tekenen. De website zelf rekent met de JavaScript-versie.
# Elke functie hieronder volgt de gelijknamige ac...-functie stap voor stap; de tussenresultaten
# die de figuren nodig hebben, worden extra teruggegeven.

import json
import math
import statistics

GRID_SIZE = 128
SMOOTH_WINDOW = 5
BASELINE_PCT = 0.05
ON_FRACTION = 0.05
LC_REST_TOL = 50
LC_RISE_TOL = 50
MIN_PEAK_ABS = 500
LC_RANGE_EMA = 0.72
LEAD_FRAMES = 50
SENSOR_EDGE_FRACTION = 0.02
SENSOR_EDGE_MAX = 60
FIT_HAMMING_N = 50
FIT_FLAT_FRACTION = 0.40
PWL_STEP_THRESHOLD = 120
STAIR_MIN_HEIGHT = 1200
STAIR_MAX_HEIGHT = 1800
EXPECTED_TREADS = 11
PEAK = 5
KNOTS_PER_SENSOR = 6
TOL = 0.20
MIN_KNOT_SPAN = 500


def moving_median(seq, w):
    if w <= 1 or len(seq) <= w:
        return list(seq)
    half = w >> 1
    out = []
    for i in range(len(seq)):
        win = sorted(seq[max(0, i - half):min(len(seq), i + half + 1)])
        out.append(win[len(win) >> 1])
    return out


def percentile_nearest(sorted_seq, frac):
    if not sorted_seq:
        return 0
    idx = round(frac * (len(sorted_seq) - 1))
    idx = min(max(idx, 0), len(sorted_seq) - 1)
    return sorted_seq[idx]


def descend_to_valley(lc, origin, direction, rest_thr):
    n = len(lc)
    i = origin
    run_min = lc[i]
    run_min_pos = i
    while 0 <= i + direction < n:
        j = i + direction
        v = lc[j]
        if v < run_min:
            run_min = v
            run_min_pos = j
        elif v >= run_min and (run_min <= rest_thr or v > run_min + LC_RISE_TOL):
            break
        i = j
    return run_min_pos


def detect_press_range(sensor_track, loadcell_track, info=None):
    """[start, end] of None. info (dict) krijgt de tussenresultaten voor de figuren."""
    n = len(sensor_track)
    if n == 0:
        return None
    s_smooth = moving_median(sensor_track, SMOOTH_WINDOW)
    s_sorted = sorted(s_smooth)
    s_baseline = percentile_nearest(s_sorted, BASELINE_PCT)
    s_peak = s_sorted[-1]
    if info is not None:
        info.update(baseline=s_baseline, peak=s_peak)
    if s_peak - s_baseline < MIN_PEAK_ABS:
        return None
    on_thr = s_baseline + ON_FRACTION * (s_peak - s_baseline)
    core_start = core_end = -1
    for i in range(n):
        if s_smooth[i] > on_thr:
            if core_start < 0:
                core_start = i
            core_end = i
    if core_start < 0:
        return None
    lc_smooth = moving_median(loadcell_track, SMOOTH_WINDOW)
    lc_baseline = percentile_nearest(sorted(lc_smooth), BASELINE_PCT)
    rest_thr = lc_baseline + LC_REST_TOL
    start = descend_to_valley(lc_smooth, core_start, -1, rest_thr)
    end = descend_to_valley(lc_smooth, core_end, +1, rest_thr)
    edge_thr = s_baseline + SENSOR_EDGE_FRACTION * (s_peak - s_baseline)
    moved = 0
    while start > 0 and moved < SENSOR_EDGE_MAX and s_smooth[start] > edge_thr:
        start -= 1
        moved += 1
    moved = 0
    while end < n - 1 and moved < SENSOR_EDGE_MAX and s_smooth[end] > edge_thr:
        end += 1
        moved += 1
    if info is not None:
        info.update(on_thr=on_thr, core=(core_start, core_end), rest_thr=rest_thr)
    return [start, end]


def ema_series(series, f):
    out = []
    acc = None
    for v in series:
        acc = v if acc is None else acc * f + v * (1 - f)
        out.append(acc)
    return out


def crop_with_lead(track, start, end):
    return [track[start]] * LEAD_FRAMES + list(track[start:end + 1]) + [track[end]] * LEAD_FRAMES


def hamming_smooth(series, n):
    n = int(n)
    if n <= 1 or len(series) < 2:
        return list(series)
    w = [0.54 - 0.46 * math.cos(2 * math.pi * i / (n - 1)) for i in range(n)]
    sw = sum(w)
    w = [x / sw for x in w]
    half = n >> 1
    L = len(series)
    out = []
    for i in range(L):
        acc = 0.0
        for k in range(n):
            j = min(L - 1, max(0, i + k - half))
            acc += series[j] * w[k]
        out.append(acc)
    return out


def tread_groups(lc_force, info=None):
    n = len(lc_force)
    if n < 5:
        return []
    lc_f = hamming_smooth(lc_force, FIT_HAMMING_N)
    slope = []
    for f in range(n):
        a = lc_f[f - 1] if f - 1 >= 0 else lc_f[f]
        b = lc_f[f + 1] if f + 1 < n else lc_f[f]
        slope.append(abs((b - a) / 2.0))
    k = max(2, round(FIT_FLAT_FRACTION * n))
    idx = sorted(range(n), key=lambda f: slope[f])      # stabiel, zoals in JavaScript
    flat = sorted(idx[:k])
    if info is not None:
        info.update(smooth=lc_f, slope=slope, flat=flat, slope_limit=slope[idx[k - 1]])
    if not flat:
        return []
    treads = []
    cur = [flat[0]]
    for i in range(1, len(flat)):
        if abs(lc_f[flat[i]] - lc_f[flat[i - 1]]) >= PWL_STEP_THRESHOLD:
            treads.append(cur)
            cur = [flat[i]]
        else:
            cur.append(flat[i])
    treads.append(cur)
    return treads


def median_over(series, group):
    return statistics.median([series[i] for i in group])


def tarra_groups(lc_force):
    groups = tread_groups(lc_force)
    if not groups:
        return []
    out = [groups[0]]
    if len(groups) > 1:
        f0 = median_over(lc_force, groups[0])
        f1 = median_over(lc_force, groups[-1])
        if abs(f1 - f0) < PWL_STEP_THRESHOLD:
            out.append(groups[-1])
    return out


def tarra_offset(series, groups):
    if not groups:
        return 0.0
    return sum(median_over(series, g) for g in groups) / len(groups)


def updown_knots(sensor_raw, lc_force):
    groups = tread_groups(lc_force)
    if not groups:
        return []
    meds = [(median_over(sensor_raw, g), median_over(lc_force, g)) for g in groups]
    peak = 0
    for j in range(1, len(meds)):
        if meds[j][1] > meds[peak][1]:
            peak = j
    knots = []
    for j in range(peak + 1):
        k = 2 * peak - j
        if j < peak and k < len(meds):
            knots.append(((meds[j][0] + meds[k][0]) / 2.0, (meds[j][1] + meds[k][1]) / 2.0))
        else:
            knots.append((meds[j][0], meds[j][1]))
    return knots


def finalize_knots(knots):
    xs, ys = [], []
    for x, y in sorted(knots):
        if xs and abs(x - xs[-1]) < 1e-9:
            ys[-1] = (ys[-1] + y) / 2.0
        else:
            xs.append(x)
            ys.append(y)
    if len(xs) < 2:
        return None
    return xs, ys


def percentile_linear(values, p):
    v = sorted(values)
    n = len(v)
    if n == 0:
        return 0.0
    pos = p * (n - 1)
    lo = int(pos)
    hi = min(lo + 1, n - 1)
    return v[lo] + (pos - lo) * (v[hi] - v[lo])


def spread_p90_p10(values):
    return percentile_linear(values, 0.9) - percentile_linear(values, 0.1)


def mean_step(medians):
    if len(medians) < 2:
        return 0.0
    return sum(abs(medians[i + 1] - medians[i]) for i in range(len(medians) - 1)) / (len(medians) - 1)


def check_shape(F):
    for j in range(PEAK):
        if not F[j] < F[j + 1]:
            return "H3: kracht niet strikt stijgend bij trede %d -> %d" % (j, j + 1)
    for j in range(PEAK, EXPECTED_TREADS - 1):
        if not F[j] > F[j + 1]:
            return "H3: kracht niet strikt dalend bij trede %d -> %d" % (j, j + 1)
    return None


def check_height(F):
    if F[PEAK] < STAIR_MIN_HEIGHT or F[PEAK] > STAIR_MAX_HEIGHT:
        return "H7: trap is %.0f g hoog (toegestaan %d tot %d g)" % (F[PEAK], STAIR_MIN_HEIGHT, STAIR_MAX_HEIGHT)
    return None


def check_symmetry(F, dF):
    lim = TOL * dF
    for j in range(PEAK):
        k = EXPECTED_TREADS - 1 - j
        diff = abs(F[j] - F[k])
        if diff > lim:
            return "H4: trede %d en %d verschillen %.0f g (> %.0f g)" % (j, k, diff, lim)
    return None


def tread_spreads(groups, force, sensor):
    fs, ss = [], []
    for g in groups:
        a, b = min(g), max(g)
        fs.append(spread_p90_p10(force[a:b + 1]))
        ss.append(spread_p90_p10(sensor[a:b + 1]))
    return fs, ss


def check_rest(fs, ss, dF, dS):
    lim_f, lim_s = TOL * dF, TOL * dS
    for j in range(len(fs)):
        if fs[j] > lim_f:
            return "H5: trede %d onrustig: kracht p90-p10 = %.0f g (> %.0f g)" % (j, fs[j], lim_f)
        if ss[j] > lim_s:
            return "H5: trede %d onrustig: sensor p90-p10 = %.0f raw (> %.0f raw)" % (j, ss[j], lim_s)
    return None


def check_knots(knots, dS):
    if len(knots) != KNOTS_PER_SENSOR:
        return "H6: %d onderscheidbare knopen (verwacht %d)" % (len(knots), KNOTS_PER_SENSOR)
    lim = TOL * dS
    for k in range(KNOTS_PER_SENSOR - 1):
        if not knots[k + 1][1] > knots[k][1]:
            return "H6: gram niet strikt stijgend bij knoop %d -> %d" % (k, k + 1)
        inc = knots[k + 1][0] - knots[k][0]
        if inc < lim:
            return "H6: raw-toename knoop %d -> %d is %.0f (< %.0f)" % (k, k + 1, inc, lim)
    span = knots[-1][0] - knots[0][0]
    if span < MIN_KNOT_SPAN:
        return "H6: raw-span %.0f < %d" % (span, MIN_KNOT_SPAN)
    return None


def pwl_lookup(raw, knots):
    """knots = [(raw, gram), ...] gesorteerd op raw."""
    n = len(knots)
    if n < 2:
        return 0.0
    if raw <= knots[0][0]:
        j = 0
    elif raw >= knots[n - 1][0]:
        j = n - 2
    else:
        j = 0
        while j + 1 < n and knots[j + 1][0] <= raw:
            j += 1
        j = min(max(j, 0), n - 2)
    t = (raw - knots[j][0]) / (knots[j + 1][0] - knots[j][0])
    return knots[j][1] + t * (knots[j + 1][1] - knots[j][1])


def calibrate_sensor(tracks, idx, lc_scale, lc_tare):
    """tracks = dict(values, lcRaw, lcRange). Geeft een dict met het resultaat en alle
    tussenresultaten (ook als de sensor wordt afgekeurd, voor zover ze bestaan)."""
    res = dict(idx=idx, status="skipped", reason="", violations=[], knots=[])
    sensor_full = [v[idx] for v in tracks["values"]]
    res["sensor_full"] = sensor_full
    rinfo = {}
    rng = detect_press_range(sensor_full, tracks["lcRange"], rinfo)
    res["range_info"] = rinfo
    if rng is None:
        res["reason"] = "H1: niet belast"
        res["violations"] = [res["reason"]]
        return res
    res["range"] = rng
    sensor = crop_with_lead(sensor_full, rng[0], rng[1])
    lc_raw = crop_with_lead(tracks["lcRaw"], rng[0], rng[1])
    force_u = [(r - lc_tare) / lc_scale for r in lc_raw]
    tgroups = tarra_groups(force_u)
    t_s = tarra_offset(sensor, tgroups)
    t_f = tarra_offset(force_u, tgroups)
    sensor_t = [v - t_s for v in sensor]
    force_t = [v - t_f for v in force_u]
    tinfo = {}
    groups = tread_groups(force_t, tinfo)
    F = [median_over(force_t, g) for g in groups]
    S = [median_over(sensor, g) for g in groups]
    res.update(sensor=sensor, force_u=force_u, force_t=force_t, tarra_sensor=t_s, tarra_force=t_f,
               tarra_groups=tgroups, groups=groups, tread_info=tinfo, F=F, S=S, n_treads=len(groups))
    if len(groups) != EXPECTED_TREADS:
        res["reason"] = "H2: %d treden (verwacht %d)" % (len(groups), EXPECTED_TREADS)
        res["violations"] = [res["reason"]]
        return res
    dF, dS = mean_step(F), mean_step(S)
    fs, ss = tread_spreads(groups, force_t, sensor)
    res.update(dF=dF, dS=dS, force_spread=fs, sensor_spread=ss)
    violations = [v for v in (check_shape(F), check_height(F), check_rest(fs, ss, dF, dS), check_symmetry(F, dF)) if v]
    knots = updown_knots(sensor_t, force_t)
    fin = finalize_knots(knots)
    knots_abs = []
    if fin is None:
        violations.append("H6: minder dan 2 onderscheidbare knopen")
    else:
        knots_abs = [(x + t_s, y) for x, y in zip(*fin)]
        v6 = check_knots(knots_abs, dS)
        if v6:
            violations.append(v6)
    res["violations"] = violations
    res["knots_candidate"] = knots_abs
    if violations:
        res["reason"] = violations[0]
        return res
    res["knots"] = [(round(x, 4), round(y, 4)) for x, y in knots_abs]
    res["status"] = "ok"
    return res


def load_recording(path):
    """Geeft (frames, meta) van een opgeslagen recording (lijst frames + afsluitend {__meta__})."""
    with open(path, "r", encoding="utf-8") as fh:
        data = json.load(fh)
    meta = None
    if data and isinstance(data[-1], dict) and "__meta__" in data[-1]:
        meta = data[-1]["__meta__"]
        data = data[:-1]
    frames = [f for f in data if isinstance(f, dict) and isinstance(f.get("sensors"), list)]
    return frames, meta


def module_tracks(frames, module_id, meta):
    values, lc_raw, lc_gram = [], [], []
    has_lc = False
    for f in frames:
        for m in f["sensors"]:
            if m.get("id") == module_id and isinstance(m.get("values"), list) and len(m["values"]) == GRID_SIZE:
                values.append(m["values"])
                lc_raw.append(m.get("loadcellRaw") or 0)
                lc_gram.append(m.get("loadcellGram") or 0)
                has_lc = has_lc or bool(m.get("hasLoadcell"))
                break
    sm = ((meta or {}).get("sensors") or {}).get(str(module_id)) or {}
    lc_scale = float(sm.get("lcScale") or 1.0)
    lc_tare = float(sm.get("lcTareOffset") or 0.0)
    force = [(r - lc_tare) / lc_scale for r in lc_raw]
    return dict(values=values, lcRaw=lc_raw, lcGram=lc_gram, hasLoadcell=has_lc, lcScale=lc_scale,
                lcTare=lc_tare, force=force, lcRange=ema_series(force, LC_RANGE_EMA))
