# The framework this plugin is built with

Griddler is built with [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins) at commit `2f9e345` (the commit in `.github/workflows/release.yml`, in both `uses:` and `tools_ref`). Update both together when you move to a newer commit.

## Options Griddler sets in `vst.json` `defines`

| Define | Why |
|---|---|
| `HAS_SONG_POS` | The engine gets MPC's song position, tempo and play state every host block (`song_pos` in `mpc_engine_t`). `mpc/schwung_midi_fx.c` turns that into 24-PPQN MIDI clock plus Start/Stop, so the pattern follows MPC's tempo and bar. |
| `HAS_DISPLAY_REV`, `DISPLAY_REV_THREAD`, `DISPLAY_REV_NO_UPDATE` | The live value lines and LEDs (mirrors such as `mod_*`, `led_*`, `lon_*`) follow the engine's `display_rev`. The wrapper scans it on its own thread about every 100 ms and reports only the values that changed, with no full display update. |

The adapter's `set_param` skips a write that would not change the value, so the screen is only redrawn when something moved.

## Credit

Griddler was first built with the tools in [saustin2010/mpc-vst-plugins](https://github.com/saustin2010/mpc-vst-plugins) (Steve A), a fork of sd88me's repository: the transport hook, Q-Link outlines (`qlink_box`, `focus_ring`) and the installer fix for names with a kind tag in brackets came from there. Thank you. The adapter in `mpc/` is based on the Schwung MIDI FX host interface.
