/* Native test for the Griddler engine: fakes the MPC host (tempo, song position, 24 PPQN clock) and checks behaviour.
 * Build + run:  gcc -O2 -Wall -Wextra -Impc -Impc/host -Isrc test/engine_test.c -o /tmp/et -lm && /tmp/et */
#include "../src/griddler_fx.c"

static double g_ppq = 0; static int g_run = 0; static double g_bpm = 120;
static float h_bpm(void) { return (float)g_bpm; }
static double h_beat(void) { return g_run ? g_ppq : -1.0; }
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

typedef struct { double t; int on, note, vel; } ev_t;
static ev_t evs[100000]; static int nev;

/* run `bars` bars from song position 0; calls hook(block_index) each block */
static void run(void *g, double bars, void (*hook)(void *, double)) {
  const int F = 128; const double sr = 44100;
  uint8_t out[16][3]; int lens[16], n;
  nev = 0; g_run = 1; g_ppq = 0;
  uint8_t m = 0xFA; process_midi(g, &m, 1, out, lens, 16);
  long frame = 0, ticks = 0; double total = bars * 4 * 60.0 / g_bpm * sr;
  for (; frame < total; frame += F) {
    double start = g_ppq, end = start + F * g_bpm / (60 * sr);
    if (hook) hook(g, g_ppq);
    for (long t = (long)floor(start * 24) + (frame ? 1 : 0); t <= (long)floor(end * 24); ++t) {
      if (t < ticks) continue;
      ticks = t + 1;
      m = 0xF8; n = process_midi(g, &m, 1, out, lens, 16);
      for (int i = 0; i < n; ++i) evs[nev++] = (ev_t){(double)frame, (out[i][0] & 0xF0) == 0x90, out[i][1], out[i][2]};
    }
    g_ppq = end;
    n = tick(g, F, 44100, out, lens, 16);
    for (int i = 0; i < n; ++i) evs[nev++] = (ev_t){(double)frame + F, (out[i][0] & 0xF0) == 0x90, out[i][1], out[i][2]};
  }
  m = 0xFC; n = process_midi(g, &m, 1, out, lens, 16); g_run = 0;
  for (int i = 0; i < n; ++i) evs[nev++] = (ev_t){(double)frame, (out[i][0] & 0xF0) == 0x90, out[i][1], out[i][2]};
}
static int count_on(int note) { int c = 0; for (int i = 0; i < nev; ++i) c += evs[i].on && evs[i].note == note; return c; }
static int count_off(int note) { int c = 0; for (int i = 0; i < nev; ++i) c += !evs[i].on && evs[i].note == note; return c; }
static double nth(int note, int on, int k) { for (int i = 0; i < nev; ++i) if (evs[i].note == note && evs[i].on == on && k-- == 0) return evs[i].t; return -1; }
static void solo_bd(void *g, const char *a, const char *b) { set_param(g, "mode", "EUCLIDEAN"); set_param(g, "sd_fill", "0"); set_param(g, "hh_fill", "0"); set_param(g, a, b); }
static void P(void *g, const char *k, const char *v) { set_param(g, k, v); }
static void *fresh(void) { void *g = create("", NULL); return g; }

static double lastmap; static void hook_read(void *g, double ppq) { (void)ppq; char b[16]; get_param(g, "mod_map_x", b, 16); lastmap = atof(b); }
static int mapmin = 999, mapmax = -1; static void hook_range(void *g, double ppq) { hook_read(g, ppq); if (lastmap < mapmin) mapmin = (int)lastmap; if (lastmap > mapmax) mapmax = (int)lastmap; }

int main(void) {
  char b[16];
  static host_api_v1_t host; host.get_bpm = h_bpm; host.get_beat_position = h_beat; move_midi_fx_init(&host);
  printf("params: %d (mirrors: %d)\n", P_COUNT, NMOD);
  for (int i = 0; i < NMOD; ++i) CHECK(k_params[k_mod_map[i][0]].max == 119, "mirror range %d", i);

  void *g = fresh(); P(g, "bd_fill", "255"); run(g, 4, 0);
  int bd = count_on(36); CHECK(bd > 4, "default BD plays (%d)", bd); CHECK(count_on(46) == 0, "OH silent by default");
  CHECK(count_on(36) == count_off(36), "every on has an off (%d/%d)", count_on(36), count_off(36)); free(g);

  g = fresh(); P(g, "oh_fill", "255"); run(g, 4, 0);
  CHECK(count_on(46) > 0, "OH %d plays when filled", count_on(46)); free(g);

  g = fresh(); P(g, "on_bd", "OFF"); P(g, "bd_fill", "255"); run(g, 2, 0); CHECK(count_on(36) == 0, "voice OFF"); free(g);
  g = fresh(); P(g, "bd_fill", "255"); P(g, "sd_fill", "255"); P(g, "solo_sd", "SOLO"); run(g, 2, 0);
  CHECK(count_on(36) == 0 && count_on(38) > 0, "solo (bd %d sd %d)", count_on(36), count_on(38)); free(g);

  g = fresh(); P(g, "mode", "EUCLIDEAN"); P(g, "bd_fill", "255"); P(g, "len_bd", "16"); run(g, 8, 0); int full = count_on(36); free(g);
  g = fresh(); P(g, "mode", "EUCLIDEAN"); P(g, "bd_fill", "255"); P(g, "prob_bd", "50"); run(g, 8, 0); int half = count_on(36);
  CHECK(half > full * 0.3 && half < full * 0.7, "probability 50%% (%d of %d)", half, full); free(g);

  g = fresh(); solo_bd(g, "bd_fill", "24"); P(g, "len_bd", "8"); run(g, 1, 0); double t0 = nth(36, 1, 0); free(g);
  g = fresh(); solo_bd(g, "bd_fill", "24"); P(g, "len_bd", "8"); P(g, "rot_bd", "3"); run(g, 1, 0); double t3 = nth(36, 1, 0);
  CHECK(t0 != t3, "rotation moves the first hit (%.0f vs %.0f)", t0, t3); free(g);

  g = fresh(); solo_bd(g, "bd_fill", "255"); P(g, "push_bd", "16"); run(g, 1, 0); double tp = nth(36, 1, 0); free(g);
  CHECK(tp > 2300 && tp < 3300, "push 16 delays ~1/2 sixteenth = ~2756 samples (got %.0f)", tp);

  { /* KEY FOLLOW: a voice plays only while its key is held; mono moves all notes together, poly takes the chord's keys in order */
    uint8_t o[16][3]; int l[16];
#define KEY(g, n, d) do { uint8_t km[3] = {(d) ? 0x90 : 0x80, (n), 100}; process_midi(g, km, 3, o, l, 16); } while (0)
#define SB(g, m) do { P(g, m, "ON"); P(g, "bd_fill", "255"); P(g, "sd_fill", "255"); P(g, "solo_bd", "SOLO"); P(g, "solo_sd", "SOLO"); } while (0)
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); run(g, 1, 0);
    CHECK(count_on(36) == 0 && count_on(41) == 0, "mono: no key held, silent"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(41) == 0, "mono: the first key is home, BD stays 36"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 46, 1); run(g, 1, 0);
    CHECK(count_on(41) > 0 && count_on(36) == 0, "mono: a key 5 above home moves BD to 41"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); run(g, 1, 0);
    CHECK(count_on(36) == 0, "mono: released, silent"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 50, 0); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(45) == 0, "mono: letting go of the newest falls back to the key still held"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); KEY(g, 43, 1); run(g, 1, 0);
    CHECK(count_on(38) > 0, "mono: home stays the first key after letting go (43 -> +2 = 38)"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_fixed", "ON"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 60, 1); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(60) == 0, "fixed root: the root key plays the kit as set"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_fixed", "ON"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 65, 1); run(g, 1, 0);
    CHECK(count_on(41) > 0 && count_on(36) == 0, "fixed root: the FIRST key is not home, 65 = root + 5 moves BD to 41"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_fixed", "ON"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 55, 1); run(g, 1, 0);
    CHECK(count_on(31) > 0, "fixed root: a key below the root moves the kit down (55 -> 31)"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_fixed", "ON"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 65, 1); KEY(g, 67, 1); KEY(g, 67, 0); run(g, 1, 0);
    CHECK(count_on(41) > 0, "fixed root: letting go of the newest falls back to the key still held"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_fixed", "ON"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 65, 1); P(g, "kf_root", "65"); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(41) == 0, "fixed root: moving ROOT while a key is held re-bases it (65 = root now)"); free(g);
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_root", "60"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 65, 1); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(41) == 0, "fixed root OFF: ROOT is ignored, the first key is home"); free(g);
    g = fresh(); { char b[16]; get_param(g, "kf_fixed", b, 16); int a = !strcasecmp(b, "OFF"); get_param(g, "kf_root", b, 16); CHECK(a && atoi(b) == 60, "new instances: FIXED ROOT off, ROOT 60 (%s)", b); get_param(g, "dig_kf_root_1", b, 16); CHECK(atoi(b) == 6, "ROOT digits show 60 (%s)", b); P(g, "kf_root", "127"); run(g, 1, 0); get_param(g, "dig_kf_root_0", b, 16); CHECK(atoi(b) == 1, "ROOT digits follow the knob (%s)", b); } free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 60, 1); KEY(g, 48, 1); run(g, 1, 0);
    CHECK(count_on(60) > 0 && count_on(48) == 0, "poly: as played, the first key takes BD"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "kf_hold", "ON"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); run(g, 1, 0);
    CHECK(count_on(41) > 0, "hold: the key keeps sounding after release"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "kf_hold", "ON"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); KEY(g, 50, 1); KEY(g, 50, 0); run(g, 1, 0);
    CHECK(count_on(50) > 0 && count_on(41) == 0, "hold: a new gesture replaces the held key"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "kf_hold", "ON"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); P(g, "kf_hold", "OFF"); run(g, 1, 0);
    CHECK(count_on(41) == 0, "hold off: latched keys let go"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "kf_hold", "ON"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); P(g, "kf_hold", "OFF"); run(g, 1, 0);
    CHECK(count_on(41) > 0, "hold off: a key still down keeps sounding"); free(g);
    g = fresh(); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); run(g, 1, 0);
    CHECK(count_on(36) > 0 && count_on(41) == 0, "classic: played keys change nothing"); free(g);
    { char b[16], c[16], d[16];   /* the IN / OUT windows */
      g = fresh(); get_param(g, "nm_in_bd", b, 16); get_param(g, "nm_out_bd", c, 16); get_param(g, "dig_nm_in_bd_1", d, 16);
      CHECK(atoi(b) == 128 && atoi(c) == 36 && atoi(d) == 10, "key follow off: IN blank, OUT = the note as set (%s %s %s)", b, c, d);
      P(g, "kf_mode", "MONO"); KEY(g, 60, 1); KEY(g, 62, 1); run(g, 1, 0);
      get_param(g, "nm_in_sd", b, 16); get_param(g, "nm_out_sd", c, 16); CHECK(atoi(b) == 62 && atoi(c) == 40, "mono: IN = the key held (62), OUT = 38 + 2 (%s %s)", b, c);
      KEY(g, 62, 0); KEY(g, 60, 0); run(g, 1, 0); get_param(g, "nm_out_sd", c, 16); CHECK(atoi(c) == 128, "mono: nothing held, OUT is blank (%s)", c); free(g);
      g = fresh(); P(g, "kf_mode", "POLY"); KEY(g, 50, 1); KEY(g, 55, 1); run(g, 1, 0);
      get_param(g, "nm_in_bd", b, 16); get_param(g, "nm_out_sd", c, 16); get_param(g, "nm_out_hh", d, 16);
      CHECK(atoi(b) == 50 && atoi(c) == 55 && atoi(d) == 128, "poly: BD follows 50, SD sends 55, HH has no key (%s %s %s)", b, c, d); free(g); }
    g = fresh(); P(g, "kf_mode", "MONO"); P(g, "kf_poly", "ON"); { char b[16], c[16]; get_param(g, "kf_mono", b, 16); get_param(g, "kf_mode", c, 16); CHECK(!strcasecmp(b, "OFF") && !strcasecmp(c, "POLY"), "POLY button replaces MONO and moves the switch to POLY (%s %s)", b, c); P(g, "kf_mode", "MONO"); get_param(g, "kf_mono", b, 16); get_param(g, "kf_poly", c, 16); CHECK(!strcasecmp(b, "ON") && !strcasecmp(c, "OFF"), "the switch to MONO presses MONO and releases POLY (%s %s)", b, c); P(g, "kf_mono", "OFF"); get_param(g, "kf_mode", b, 16); CHECK(!strcasecmp(b, "OFF"), "no button pressed = switch OFF (%s)", b); } free(g);
    g = fresh(); { char b[16]; get_param(g, "kf_mode", b, 16); int a = !strcasecmp(b, "OFF"); get_param(g, "kf_mono", b, 16); a = a && !strcasecmp(b, "OFF"); get_param(g, "kf_poly", b, 16); CHECK(a && !strcasecmp(b, "OFF"), "new instances start with KEY FOLLOW off"); } free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); run(g, 1, 0);
    CHECK(count_on(41) > 0 && count_on(36) == 0, "poly arp: the first key takes BD"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "sd_fill", "255"); P(g, "solo_sd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); run(g, 1, 0);
    CHECK(count_on(50) > 0 && count_on(38) == 0, "poly arp: the second key takes SD"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 41, 0); run(g, 1, 0);
    CHECK(count_on(41) == 0 && count_on(36) == 0, "poly arp: BD is silent once its key is released"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "sd_fill", "255"); P(g, "solo_sd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 41, 0); run(g, 1, 0);
    CHECK(count_on(50) > 0, "poly arp: SD keeps playing while its own key is held"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO");
    KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 52, 1); KEY(g, 55, 1); KEY(g, 60, 1); run(g, 1, 0);
    CHECK(count_on(41) > 0 && count_on(60) == 0, "poly: a fifth key with four held is ignored, nothing resets"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 52, 1); KEY(g, 55, 1); KEY(g, 41, 0); KEY(g, 60, 1); run(g, 1, 0);
    CHECK(count_on(60) > 0 && count_on(41) == 0, "poly: letting go of the first key frees BD, the next key takes BD"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "sd_fill", "255"); P(g, "solo_sd", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 52, 1); KEY(g, 55, 1); KEY(g, 41, 0); KEY(g, 60, 1); run(g, 1, 0);
    CHECK(count_on(50) > 0 && count_on(60) == 0, "poly: the other keys keep their voices when one is replaced (SD still 50)"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "oh_fill", "255"); P(g, "solo_oh", "SOLO"); KEY(g, 41, 1); KEY(g, 50, 1); KEY(g, 52, 1); KEY(g, 55, 1); KEY(g, 55, 0); KEY(g, 62, 1); run(g, 1, 0);
    CHECK(count_on(62) > 0 && count_on(55) == 0, "poly: letting go of the fourth key frees OH, the next key takes OH"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); KEY(g, 41, 1); KEY(g, 41, 0); KEY(g, 50, 1); run(g, 1, 0);
    CHECK(count_on(50) > 0 && count_on(41) == 0, "poly arp: a key pressed with none held starts a new set"); free(g);
    g = fresh(); P(g, "kf_mode", "POLY"); P(g, "bd_fill", "255"); P(g, "solo_bd", "SOLO"); run(g, 1, 0);
    CHECK(count_on(36) == 0, "poly arp: no keys, silent"); free(g);
  }
  g = fresh(); solo_bd(g, "bd_fill", "32"); P(g, "gate_bd", "12"); run(g, 1, 0);
  double on0 = nth(36, 1, 0), off0 = nth(36, 0, 0);
  CHECK(off0 - on0 > 10000 && off0 - on0 < 12500, "gate 12 ticks ~ 11025 samples (on %.0f off %.0f)", on0, off0); free(g);

  g = fresh(); solo_bd(g, "bd_fill", "255"); run(g, 1, 0); double plain = nth(36, 1, 1) - nth(36, 1, 0); free(g);
  g = fresh(); solo_bd(g, "bd_fill", "255"); P(g, "swing_amt", "100"); run(g, 1, 0);
  double gap = nth(36, 1, 1) - nth(36, 1, 0), gap2 = nth(36, 1, 2) - nth(36, 1, 1);
  CHECK(gap > plain + 2000 && gap2 < plain - 2000, "swing 100%%: long-short (%.0f, %.0f vs %.0f straight)", gap, gap2, plain); free(g);

  /* LFO: sync sine on MAP X, depth full -> mirror sweeps */
  g = fresh(); P(g, "lfo1_dest", "MAP X"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "SYNC"); P(g, "lfo1_div", "1 BAR");
  mapmin = 999; mapmax = -1; run(g, 2, hook_range);
  CHECK(mapmax - mapmin > 92, "sync LFO sweeps map_x mirror (%d..%d)", mapmin, mapmax); free(g);
  g = fresh(); P(g, "lfo1_dest", "MAP X"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "FREE"); P(g, "lfo1_rate", "200");
  mapmin = 999; mapmax = -1; run(g, 2, hook_range);
  CHECK(mapmax - mapmin > 67, "free LFO sweeps (%d..%d)", mapmin, mapmax); free(g);
  g = fresh(); mapmin = 999; mapmax = -1; run(g, 1, hook_range); CHECK(mapmin == 60 && mapmax == 60, "no LFO: mirror == knob"); 
  get_param(g, "map_x", b, 16); CHECK(atoi(b) == 128, "knob itself untouched"); free(g);
  static const char *const wv[7] = {"SIN","TRI","UP","DOWN","SQR","S+H","SMOOTH RND"};
  for (int w = 0; w < 7; ++w) { g = fresh(); P(g, "lfo1_wave", wv[w]);
    P(g, "lfo1_dest", "MAP X"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "SYNC"); P(g, "lfo1_div", "1/2"); mapmin = 999; mapmax = -1; run(g, 2, hook_range);
    CHECK(mapmax - mapmin > 10, "wave %d moves (%d..%d)", w, mapmin, mapmax); free(g); }

  /* display_rev: constant without LFOs, changes while one moves a value */
  g = fresh(); P(g, "bd_fill", "0"); P(g, "sd_fill", "0"); P(g, "hh_fill", "0"); run(g, 1, 0); get_param(g, "display_rev", b, 16); { int r0 = atoi(b); run(g, 1, 0); get_param(g, "display_rev", b, 16); CHECK(atoi(b) == r0, "rev steady without LFO"); } free(g);
  g = fresh(); P(g, "lfo1_dest", "MAP X"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "SYNC"); P(g, "lfo1_div", "1 BAR"); run(g, 2, 0);
  get_param(g, "display_rev", b, 16); CHECK(atoi(b) > 5, "rev advances with an LFO (%s)", b); free(g);

  /* LED lights on a note, holds ~120 ms, fades */
  g = fresh(); solo_bd(g, "bd_fill", "255");
  { uint8_t o[16][3]; int l[16]; char s[16]; g_run = 1; g_ppq = 0; uint8_t m = 0xFA; process_midi(g, &m, 1, o, l, 16); m = 0xF8; process_midi(g, &m, 1, o, l, 16);
    get_param(g, "led_bd", s, 16); CHECK(atoi(s) == 3, "LED lights (%s)", s);
    for (int i = 0; i < 40; ++i) tick(g, 128, 44100, o, l, 16);
    get_param(g, "led_bd", s, 16); CHECK(atoi(s) == 3, "LED holds (%s)", s);
    for (int i = 0; i < 80; ++i) tick(g, 128, 44100, o, l, 16);
    get_param(g, "led_bd", s, 16); CHECK(atoi(s) < 3, "LED fades (%s)", s); g_run = 0; } free(g);
  /* 7-segment digits and Hz range */
  g = fresh(); P(g, "map_x", "255"); get_param(g, "dig_map_x_0", b, 16); int d0 = atoi(b); get_param(g, "dig_map_x_1", b, 16); int d1 = atoi(b); get_param(g, "dig_map_x_2", b, 16);
  CHECK(d0 == 2 && d1 == 5 && atoi(b) == 5, "digits of 255 (%d %d %s)", d0, d1, b);
  P(g, "map_x", "7"); get_param(g, "dig_map_x_0", b, 16); d0 = atoi(b); get_param(g, "dig_map_x_2", b, 16); CHECK(d0 == 10 && atoi(b) == 7, "leading blanks (%d %s)", d0, b);
  P(g, "lfo1_rate", "0"); get_param(g, "dig_lfo1_rate_0", b, 16); CHECK(atoi(b) == 11, "0.017 Hz (%s)", b);
  P(g, "lfo1_rate", "255"); get_param(g, "dig_lfo1_rate_0", b, 16); d0 = atoi(b); get_param(g, "dig_lfo1_rate_1", b, 16); CHECK(d0 == 1 && atoi(b) == 0, "1000 Hz (%d %s)", d0, b);
  CHECK(fabs(rate_hz(0) - 1.0 / 60) < 1e-4 && fabs(rate_hz(255) - 1000) < 0.5, "rate 1/min..1kHz"); free(g);
  /* per-group ITEM: only the chosen destination moves */
  g = fresh(); P(g, "lfo1_dest", "OH FILL"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "SYNC"); P(g, "lfo1_div", "1 BAR"); P(g, "oh_fill", "128");
  { int lo = 999, hi = -1; for (int k = 0; k < 40; ++k) { g_run = 1; g_ppq = k * 0.1; uint8_t o[16][3]; int l[16]; uint8_t m = 0xFA; process_midi(g, &m, 1, o, l, 16); m = 0xF8; ((grid_t *)g)->tick = 0; process_midi(g, &m, 1, o, l, 16); tick(g, 2000, 44100, o, l, 16);
      get_param(g, "mod_oh_fill", b, 16); int v = atoi(b); if (v < lo) lo = v; if (v > hi) hi = v; get_param(g, "mod_bd_fill", b, 16); CHECK(atoi(b) == 60, "other fills untouched"); }
    CHECK(hi - lo > 67, "LFO moves only the chosen item (%d..%d)", lo, hi); g_run = 0; } free(g);

  /* full depth reaches the whole range: BD fill 0 + sine sweeps up to the top */
  g = fresh(); P(g, "lfo1_dest", "BD FILL"); P(g, "bd_fill", "0"); P(g, "lfo1_depth", "255"); P(g, "lfo1_sync", "SYNC"); P(g, "lfo1_div", "1 BAR");
  { int hi = 0; for (int k = 0; k < 120; ++k) { g_run = 1; g_ppq = k * 0.04; uint8_t o[16][3]; int l[16]; tick(g, 2000, 44100, o, l, 16); get_param(g, "mod_bd_fill", b, 16); if (atoi(b) > hi) hi = atoi(b); }
    CHECK(hi >= 116, "sine at full depth reaches the top (%d of 119)", hi); g_run = 0; } free(g);
  /* solo turns the voice on; turning a voice off clears its solo */
  g = fresh(); P(g, "on_sd", "OFF"); P(g, "solo_sd", "SOLO"); get_param(g, "on_sd", b, 16); CHECK(!strcmp(b, "ON"), "solo turns the voice on (%s)", b);
  P(g, "on_sd", "OFF"); get_param(g, "solo_sd", b, 16); CHECK(!strcmp(b, "OFF"), "off clears solo (%s)", b); free(g);
  /* lights: others pulse red while a solo is active, the soloed voice is green */
  g = fresh(); { uint8_t o[16][3]; int l[16]; tick(g, 128, 44100, o, l, 16); get_param(g, "lon_bd", b, 16); CHECK(atoi(b) >= 1 && atoi(b) <= 3, "ON light green (%s)", b);
    P(g, "solo_hh", "SOLO"); int red = 0, seen[8] = {0}; for (int k = 0; k < 800; ++k) { tick(g, 128, 44100, o, l, 16); get_param(g, "lon_bd", b, 16); int v = atoi(b); if (v >= 4) red = 1; seen[v]++; }
    CHECK(red, "ON voices pulse red during a solo"); CHECK(seen[4] && seen[6], "red pulse moves through its levels");
    get_param(g, "lon_hh", b, 16); CHECK(atoi(b) >= 1 && atoi(b) <= 3, "soloed voice is green (%s)", b); get_param(g, "lso_hh", b, 16); CHECK(atoi(b) >= 1 && atoi(b) <= 3, "SOLO light (%s)", b);
    get_param(g, "lso_bd", b, 16); CHECK(atoi(b) == 0, "SOLO light off elsewhere");
    P(g, "solo_hh", "OFF"); tick(g, 128, 44100, o, l, 16); get_param(g, "lon_bd", b, 16); CHECK(atoi(b) <= 3, "red stops with the solo (%s)", b); } free(g);
  /* integer digit windows never use a decimal-point frame */
  CHECK(k_params[P_DIG_MAP_X_0].max == 10, "integer digits have no decimal frames");

  /* state round trip, mirrors not saved */
  g = fresh(); P(g, "bd_fill", "200"); P(g, "lfo3_div", "1/8 TRIPLET"); char st[8192]; int n = get_param(g, "state", st, sizeof st);
  CHECK(n > 0 && !strstr(st, "mod_"), "state excludes mirrors (%d bytes)", n);
  void *g2 = fresh(); P(g2, "state", st); get_param(g2, "bd_fill", b, 16); CHECK(atoi(b) == 200, "state restores"); get_param(g2, "lfo3_div", b, 16); CHECK(!strcmp(b, "1/8 TRIPLET"), "enum restores (%s)", b);
  P(g2, "mod_map_x", "7"); get_param(g2, "mod_map_x", b, 16); CHECK(atoi(b) != 7, "host cannot write mirrors"); free(g); free(g2);

  g = fresh(); get_param(g, "nm_bd", b, 16); CHECK(atoi(b) == 36, "note name mirror starts at the BD note (%s)", b);
  P(g, "bd_note", "41"); run(g, 1, 0); get_param(g, "nm_bd", b, 16); CHECK(atoi(b) == 41, "note name follows the note number (%s)", b);
  P(g, "nm_bd", "7"); get_param(g, "nm_bd", b, 16); CHECK(atoi(b) == 41, "host cannot write the note name mirror");
  get_param(g, "state", st, sizeof st); CHECK(!strstr(st, "nm_"), "state excludes the note name mirrors"); free(g);

  printf(fails ? "FAILED (%d)\n" : "PASSED\n", fails); return fails != 0;
}
