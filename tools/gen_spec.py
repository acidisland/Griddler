"""Griddler parameter spec (single source). Imported by gen.py. Parameter ORDER is the VST index: only append."""
VOICES = ["BD", "SD", "HH", "OH", "CP"]
NLFO = 4
WAVES = ["SIN", "TRI", "UP", "DOWN", "SQR", "RND"]
DIVS = ["8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16",
        "1/2 TRIPLET", "1/4 TRIPLET", "1/8 TRIPLET", "1/16 TRIPLET", "1/2 DOTTED", "1/4 DOTTED", "1/8 DOTTED", "1/16 DOTTED"]
GROUPS = ["OFF", "MAP", "FILL", "LENGTH", "ROTATE", "PROBABILITY", "VELOCITY", "FEEL"]
# one ITEM parameter per group, so the screen can list that group's real destination names
ITEMSETS = [("map", ["MAP X", "MAP Y", "CHAOS"]), ("fill", [v + " FILL" for v in VOICES]), ("len", [v + " LENGTH" for v in VOICES]),
            ("rot", [v + " ROTATE" for v in VOICES]), ("prob", [v + " PROB" for v in VOICES]),
            ("vel", ["ACCENT", "NORMAL"]), ("feel", ["SWING AMOUNT"] + [v + " PUSH" for v in VOICES])]

PARAMS = []   # (key, NAME, min, max, default, options)
def num(key, name, lo, hi, df): PARAMS.append((key, name, lo, hi, df, None))
def opt(key, name, options, df=0): PARAMS.append((key, name, 0, len(options) - 1, df, options))
L = lambda v: v.lower()

opt("mode", "MODE", ["DRUMS", "EUCLIDEAN"])
num("map_x", "MAP X", 0, 255, 128); num("map_y", "MAP Y", 0, 255, 128); num("chaos", "CHAOS", 0, 255, 0)
for v in VOICES: num(L(v) + "_fill", v + " FILL", 0, 255, 128 if v in ("BD", "SD", "HH") else 0)
for v in VOICES: num("len_" + L(v), v + " LEN", 1, 32, 16)
opt("resolution", "RESOLUTION", ["1/16", "1/32"])
opt("swing", "SWING", ["OFF", "LIGHT", "MEDIUM", "HEAVY"])
for v, n in zip(VOICES, (36, 38, 42, 46, 39)): num(L(v) + "_note", v + " NOTE", 0, 127, n)
num("accent_vel", "ACCENT VEL", 1, 127, 127); num("normal_vel", "NORMAL VEL", 1, 127, 90); num("channel", "CHANNEL", 1, 16, 1)
num("swing_amt", "SWING AMT", 0, 100, 0)
for v in VOICES: num("rot_" + L(v), v + " ROT", 0, 31, 0)
for v in VOICES: opt("on_" + L(v), v + " ON", ["OFF", "ON"], 1)
for v in VOICES: opt("solo_" + L(v), v + " SOLO", ["OFF", "SOLO"])
for v in VOICES: num("prob_" + L(v), v + " PROB", 0, 100, 100)
for v in VOICES: num("vel_" + L(v), v + " VEL", 1, 100, 100)
for v in VOICES: num("gate_" + L(v), v + " GATE", 1, 24, 1)
for v in VOICES: num("push_" + L(v), v + " PUSH", 0, 16, 0)
for n in range(1, NLFO + 1):
    p, t = "lfo%d_" % n, "LFO%d " % n
    opt(p + "wave", t + "WAVE", WAVES); opt(p + "sync", t + "CLOCK", ["FREE", "SYNC"], 1)
    num(p + "rate", t + "RATE", 0, 255, 128); opt(p + "div", t + "DIV", DIVS, 7)
    num(p + "depth", t + "DEPTH", 0, 255, 0); opt(p + "grp", t + "TARGET", GROUPS)
    for g, names in ITEMSETS: opt(p + "i_" + g, t + "ITEM " + g.upper(), names)

_by = {p[0]: p for p in PARAMS}
MOD_TARGETS = (["map_x", "map_y", "chaos"] + [L(v) + "_fill" for v in VOICES] + ["len_" + L(v) for v in VOICES]
               + ["rot_" + L(v) for v in VOICES] + ["prob_" + L(v) for v in VOICES]
               + ["accent_vel", "normal_vel", "swing_amt"] + ["push_" + L(v) for v in VOICES])
for k in MOD_TARGETS:
    _, name, lo, hi, df, _o = _by[k]; num("mod_" + k, "~" + name, lo, hi, df)
for v in VOICES: num("led_" + L(v), "~LED " + v, 0, 3, 0)

# knobs with a 7-segment window: (key, kind)  kind 0 = integer, 1 = Hz from the 0-255 rate knob
DISPLAYED = ([(k, 0) for k in ("map_x", "map_y", "chaos", "accent_vel", "normal_vel", "swing_amt", "channel")]
             + [(L(v) + "_fill", 0) for v in VOICES] + [(p + L(v), 0) for p in ("prob_", "vel_", "gate_", "push_", "len_", "rot_") for v in VOICES]
             + [(L(v) + "_note", 0) for v in VOICES]
             + [("lfo%d_depth" % n, 0) for n in range(1, NLFO + 1)] + [("lfo%d_rate" % n, 1) for n in range(1, NLFO + 1)])

def ndig(key, kind): return 4 if kind == 1 else len(str(_by[key][3]))

def digits_for(kind, val, nd):
    if kind == 1:
        hz = (1 / 60) * 60000 ** (val / 255)
        s = "%.3f" % hz if hz < 9.9995 else "%.2f" % hz if hz < 99.995 else "%.1f" % hz if hz < 999.95 else "%.0f" % hz
    else: s = str(val)
    out = [10] * nd; digs = sum(c != "." for c in s); pos = max(0, nd - digs)
    for c in s:
        if c == ".":
            if pos > 0 and out[pos - 1] < 10: out[pos - 1] += 11
        elif pos < nd: out[pos] = int(c); pos += 1
    return out

for key, kind in DISPLAYED:
    nd = ndig(key, kind); df = digits_for(kind, _by[key][4], nd)
    for i in range(nd): num("dig_%s_%d" % (key, i), "~%s D%d" % (_by[key][1], i), 0, 20, df[i])

KEYS = [p[0] for p in PARAMS]
assert len(set(KEYS)) == len(KEYS)
