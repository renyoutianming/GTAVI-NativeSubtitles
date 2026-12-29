# GtaSub.asi (AudioProbe)

`GtaSub.asi` is the audio probe ASI from the GtaSub-Native project
(https://github.com/k1447266100-alt/GtaSub-Native, AudioProbe v2, "GtaSub AudioProbe").
It is redistributed unmodified (SHA-256
`84ca6b598f26e0ed1370a7dda78cd778d7b3bba3ceb1ed0cea3b71c8ac7cc370`) so that the
GtaNativeSub audio caption bridge has a probe to read.

When loaded by VISE or ViceHook it hooks the game's speech / radio lookups and
writes `AudioProbe.state`, `AudioProbe.speech`, `AudioProbe.lookups` and
`AudioProbe.aim` next to the ASI. GtaNativeSub's bundled Python worker
(`tools/native_subtitles_worker.py`) converts those files into captions that
are queued through the game's native `subtitle_add` function.

Only the probe ASI is shipped. The old GtaSubNative overlay
(`GtaSub\GtaSubNative.exe` and its `GameSub` data folder) is intentionally not
included: subtitles are rendered by the game itself, so the probe's autolaunch
of `GtaSubNative.exe` simply finds nothing and is skipped.

The upstream license text is in `LICENSE` beside this file.
