"""Griddler parameter spec (single source). Imported by gen.py. Parameter ORDER is the VST index: only append."""
VOICES = ["BD", "SD", "HH", "OH"]
NLFO = 4
WAVES = ["SIN", "TRI", "UP", "DOWN", "SQR", "S+H", "SMOOTH RND"]   # S+H and SMOOTH are random: a new value each cycle, held or glided to
DIVS = ["8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16",
        "1/2 TRIPLET", "1/4 TRIPLET", "1/8 TRIPLET", "1/16 TRIPLET", "1/2 DOTTED", "1/4 DOTTED", "1/8 DOTTED", "1/16 DOTTED"]
# ONE destination list per LFO, grouped (adjacent parameters sit together in the dropdown): OFF, then MAP, FILL, PROBABILITY,
# VELOCITY, GATE, LENGTH, ROTATE. DEST_GROUPS = (heading, [(key, option name)]) in dropdown order.
DEST_GROUPS = [("MAP", [("map_x", "MAP X"), ("map_y", "MAP Y"), ("chaos", "CHAOS")]),
               ("FILL", [(v.lower() + "_fill", v + " FILL") for v in VOICES]),
               ("PROBABILITY", [("prob_" + v.lower(), v + " PROB") for v in VOICES]),
               ("VELOCITY", [("vel_" + v.lower(), v + " VEL") for v in VOICES]),
               ("GATE", [("gate_" + v.lower(), v + " GATE") for v in VOICES]),
               ("LENGTH", [("len_" + v.lower(), v + " LEN") for v in VOICES]),
               ("ROTATE", [("rot_" + v.lower(), v + " ROT") for v in VOICES])]
DESTS = ["OFF"] + [n for _, items in DEST_GROUPS for _, n in items]
DEST_KEYS = [k for _, items in DEST_GROUPS for k, _ in items]
RING_FRAMES = 120         # live-value line positions (mod_ mirrors run 0..RING_FRAMES-1)
LIGHT_FRAMES = 7          # lon_/lso_: 0 off, 1-3 green (3 = hit), 4-6 red pulse

PARAMS = []   # (key, NAME, min, max, default, options)
def num(key, name, lo, hi, df): PARAMS.append((key, name, lo, hi, df, None))
def opt(key, name, options, df=0): PARAMS.append((key, name, 0, len(options) - 1, df, options))
L = lambda v: v.lower()

opt("mode", "MODE", ["CLASSIC", "EUCLIDEAN"])
num("map_x", "MAP X", 0, 255, 128); num("map_y", "MAP Y", 0, 255, 128); num("chaos", "CHAOS", 0, 255, 0)
for v in VOICES: num(L(v) + "_fill", v + " FILL", 0, 255, 128 if v in ("BD", "SD", "HH") else 0)
for v in VOICES: num("len_" + L(v), v + " LEN", 1, 32, 16)
opt("resolution", "RESOLUTION", ["1/16", "1/32"])
opt("swing", "SWING", ["LIGHT", "MEDIUM", "HEAVY"], 2)
for v, n in zip(VOICES, (36, 38, 42, 46)): num(L(v) + "_note", v + " NOTE", 0, 127, n)
num("accent_vel", "ACCENT VEL", 1, 127, 127); num("normal_vel", "NORMAL VEL", 1, 127, 90); num("channel", "CHANNEL", 1, 16, 1)
num("swing_amt", "SWING AMT", 0, 100, 0)
for v in VOICES: num("rot_" + L(v), v + " ROT", 0, 31, 0)
for v in VOICES: opt("on_" + L(v), "ON", ["OFF", "ON"], 1)
for v in VOICES: opt("solo_" + L(v), "SOLO", ["OFF", "SOLO"])
for v in VOICES: num("prob_" + L(v), v + " PROB", 0, 100, 100)
for v in VOICES: num("vel_" + L(v), v + " VEL", 1, 100, 100)
for v in VOICES: num("gate_" + L(v), v + " GATE", 1, 24, 1)
for v in VOICES: num("push_" + L(v), v + " PUSH", 0, 16, 0)
for n in range(1, NLFO + 1):
    p, t = "lfo%d_" % n, "LFO%d " % n
    opt(p + "wave", t + "WAVE", WAVES); opt(p + "sync", t + "CLOCK", ["FREE", "SYNC"], 1)
    num(p + "rate", t + "RATE", 0, 255, 128); opt(p + "div", t + "DIV", DIVS, 7)
    num(p + "depth", t + "DEPTH", 0, 255, 0); opt(p + "dest", t + "TARGET", DESTS)

_by = {p[0]: p for p in PARAMS}
MOD_TARGETS = list(DEST_KEYS)
for k in MOD_TARGETS:   # live-value mirrors: the knob's position (knob + LFOs) as a ring-line frame, 0..RING_FRAMES-1
    _, name, lo, hi, df, _o = _by[k]; num("mod_" + k, "~" + name, 0, RING_FRAMES - 1, round((df - lo) / (hi - lo) * (RING_FRAMES - 1)))
for v in VOICES: num("led_" + L(v), "~LED " + v, 0, 3, 0)
for v in VOICES: num("lon_" + L(v), "~ON LIGHT " + v, 0, LIGHT_FRAMES - 1, 1)
for v in VOICES: num("lso_" + L(v), "~SOLO LIGHT " + v, 0, LIGHT_FRAMES - 1, 0)

# knobs with a 7-segment window: (key, kind)  kind 0 = integer, 1 = Hz from the 0-255 rate knob
DISPLAYED = ([(k, 0) for k in ("map_x", "map_y", "chaos", "channel")]
             + [(p + L(v), 0) for p in ("prob_", "len_", "rot_") for v in VOICES]
             + [(L(v) + "_note", 0) for v in VOICES] + [("lfo%d_rate" % n, 1) for n in range(1, NLFO + 1)])

def ndig(key, kind): return 4 if kind == 1 else len(str(_by[key][3]))

def digits_for(kind, val, nd):
    if kind == 1:
        hz = (1 / 60) * 60000 ** (val / 255)
        s = "%.3f" % hz if hz < 9.9995 else "%.2f" % hz if hz < 99.995 else "%.1f" % hz if hz < 999.95 else "%.0f" % hz
    else: s = str(val)
    if kind == 2 and val > 127: return [10] * nd
    out = [10] * nd; digs = sum(c != "." for c in s); pos = max(0, nd - digs)
    for c in s:
        if c == ".":
            if pos > 0 and out[pos - 1] < 10: out[pos - 1] += 11
        elif pos < nd: out[pos] = int(c); pos += 1
    return out

for key, kind in DISPLAYED:
    nd = ndig(key, kind); df = digits_for(kind, _by[key][4], nd)
    for i in range(nd): num("dig_%s_%d" % (key, i), "~%s D%d" % (_by[key][1], i), 0, 20 if kind == 1 else 10, df[i])   # integers: no decimal-point frames

# note names: a copy of each voice's note number (appended last so the order of the released parameters never changes), drawn as C1, F#1 ...
for v, n in zip(VOICES, (36, 38, 42, 46)): num("nm_" + L(v), "~NOTE NAME " + v, 0, 127, n)

# key follow (1.1.0), appended after the released parameters so saved projects load with it OFF. All four buttons off = the notes as set.
# MONO: the first key played is "home", other keys move the kit relative to it (newest held key wins);
# POLY: each key takes the lowest free voice of BD, SD, HH, OH; letting go frees only that voice. A voice sounds only while its key is held,
# unless HOLD latches them. One of the two modes at a time.
for k, n in (("kf_mono", "MONO"), ("kf_poly", "POLY"), ("kf_hold", "HOLD")): opt(k, n, ["OFF", "ON"])
num("lhold", "~HOLD LIGHT", 0, LIGHT_FRAMES - 1, 0)
# fixed root (MONO only): off = the first key played is home; on = home is the ROOT note (a key at ROOT plays the kit as set).
opt("kf_fixed", "FIXED ROOT", ["OFF", "ON"])
num("kf_root", "ROOT", 0, 127, 60)
_kd = ("kf_root", 0); _nd = 3; _df = digits_for(0, 60, _nd)   # 3 digits (0-127)
for i in range(_nd): num("dig_kf_root_%d" % i, "~ROOT D%d" % i, 0, 10, _df[i])
DISPLAYED.append(_kd)
num("nm_root", "~NOTE NAME ROOT", 0, 127, 60)
# the KEY FOLLOW IN / OUT windows: per voice the key it follows and the note it sends (128 = blank). Value mirrors, digits, then the name windows read the value.
for io in ("in", "out"):
    for v, n in zip(VOICES, (36, 38, 42, 46)):
        k = "nm_%s_%s" % (io, L(v)); num(k, "~%s %s" % (io.upper(), v), 0, 128, 128 if io == "in" else n)
        for i in range(3): num("dig_%s_%d" % (k, i), "~%s D%d" % (k, i), 0, 10, 10 if io == "in" else digits_for(2, n, 3)[i])
        DISPLAYED.append((k, 2))
# the three-way KEY FOLLOW switch for Q-Link 1 (OFF / MONO / POLY): the MONO and POLY buttons (neither pressed = off) and this follow each other
opt("kf_mode", "KEY FOLLOW", ["OFF", "MONO", "POLY"])
_by = {p[0]: p for p in PARAMS}

KEYS = [p[0] for p in PARAMS]
assert len(set(KEYS)) == len(KEYS)
