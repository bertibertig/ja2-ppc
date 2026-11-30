# Milestones

One folder per milestone (docs/plan.md): what was shown, on which machine,
with which build, and the screenshots. Mac pictures come from the PowerBook
G3 Lombard (Mac OS 9.2.2; autotest `shot` pictures, collected by
`tools/machw.py autotest` / macdbg project `ja2`); Windows reference pictures
come from the `winref` skill (GOG `ja2.exe` 1.12.1, German, under Wine).
Comparisons use `tools/compare_screens.py` (5 bits per channel, one step
tolerance).

Milestones up to m7.1 were set up afterwards (2026-11-29) from the git
history and the PowerBook runs of 2026-10-28/29 kept in `.hw-out/`; their
dates are the dates of those runs. From m3.4 on, every milestone is
recorded when it is reached, as in RA2 PPC and Siedler 4 PPC.

Screenshots are committed beside each README (owner's decision,
2026-11-29, also for the public repository).

| Milestone | Date | Shown |
|---|---|---|
| [m0](m0/) | 2026-10-28 | Phase 0: Retro68 GCC 16.1, SDL fork with the event-pump patch, autotest, profiler, QEMU 9.2.2 and DingusPPC 8.6, Windows reference; no pictures |
| [m1.1](m1.1/) | 2026-10-28 | Intro movies decoded natively from Intro.slf (Smacker, bit-identical to FFmpeg) at 14.4–14.9 of 15 fps on the PowerBook |
| [m1.2](m1.2/) | 2026-10-28 | Phase 1 exit: SGP core and video layer (STCI, video objects/surfaces, software DirectDraw, 2D blitters) on the PowerBook |
| [m2.1](m2.1/) | 2026-10-29 | Phase 2: the original game loop and menus (main menu, options, game options, credits, intro) on the PowerBook; `phase2-menus.txt` passes; options 98.4 % against Windows |
| [m3.1](m3.1/) | 2026-10-29 | The original laptop: mail, AIM, files, history, personnel, finances on the PowerBook; six of seven screens 100 % against Windows |
| [m3.2](m3.2/) | 2026-10-29 | Hiring an AIM merc (Gus, one day): video conference, contract, money, personnel on the PowerBook |
| [m3.3](m3.3/) | 2026-10-29 | Laptop sites: links, Bobby Ray, funeral, florist, insurance, MERC, IMP, e-mails on later days; 99.4–100 % against Windows |
| [m3.4](m3.4/) | 2026-11-29 | Platform update from RA2/Siedler 4 PPC: CopyBits present (+20–50 % laptop fps), file cache, pooled allocator, HoldMemory, yields; macdbg debug channel, QEMU agent VM, host regression, playtest kit |
| [m3.5](m3.5/) | 2026-11-29 | Time passing (warp), Gus arrives in Omerta, insurance contract, Speck's e-mail, M.E.R.C. account and hire (Haywire); in full screen on the PowerBook |
| [m3.6](m3.6/) | 2026-11-30 | Phase 3 exit: sites 99.4–100 % and IMP 100 % (11 screens) against Windows on the PowerBook; `IMP.dat` byte-identical except the game's own dice |
| [m4.1](m4.1/) | 2026-11-30 | QEMU/host: the whole tactical/strategic code compiled; Omerta (A9) after the helicopter drop, 100 % against Windows; PowerBook open |
| [m4.2](m4.2/) | 2026-11-30 | QEMU/host: Gus lands, interface panels, the interrupt starts the turn-based fight; PowerBook open |
| [m4.3](m4.3/) | 2026-11-30 | QEMU/host: walking (path, confirm), inventory panel, day light, map ambience loaded; PowerBook and sound by ear open |
| [m4.4](m4.4/) | 2026-11-30 | QEMU/host: Phase 4 exit: aim, fire, an enemy falls; the AI's turn with its surrender offer; PowerBook open |
| [m7.1](m7.1/) | 2026-10-29 | Sound ahead of tactical: IMA ADPCM merc speech with lip sync, 16-bit button clicks; accepted by ear on the PowerBook |

Next (docs/plan.md): m4.1–m4.4 on the PowerBook, then Phase 5 (map
screen, travel, towns).
