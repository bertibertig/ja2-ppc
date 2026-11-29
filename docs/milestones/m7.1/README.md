# m7.1 — Speech and 16-bit sounds (2026-10-29)

Phase 7 moved ahead of tactical. `793932d`: IMA ADPCM (format 0x11) in
`sgp_mss.c`, bit-identical to FFmpeg (`tools/imatest.c`), `Tactical/GAP.C`
for lip sync. `2eac6b7`: 16-bit PCM swapped in the Miles layer (button
clicks were static before).

Scripts: `tests/autotest/listen-aim-speech.txt`, `listen-buttons.txt`.

## PowerBook G3 Lombard (Mac OS 9.2.2)

Both `result=pass`. Accepted by ear by the owner (2026-10-29, `448ddc5`): AIM
speech is clear, with the right pitch, tempo, volume and lip sync. Menu and
options clicks are clean.

| | |
|---|---|
| AIM conference after the speech | ![](powerbook-01-aim-speech.png) |
| Options screen after the clicks | ![](powerbook-02-options-clicks.png) |
