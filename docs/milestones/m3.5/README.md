# m3.5 — Time passing, arrivals, M.E.R.C. hiring, insurance (2026-11-29)

Time passes, the strategic events fire, hired mercs arrive in Omerta, the
M.E.R.C. site opens after Speck's e-mail and hires a merc, and an AIM merc is
insured. Everything runs in the original code: newly ported are
`Strategic/Strategic Merc Handler.c`, `Strategic Event Handler.c`,
`Strategic Movement.c` and `Tactical/Squads.c` (docs/findings.md "Time
passing and arrivals").

On Windows, too, no time passes in the laptop; the player compresses time
on the map screen (Phase 5). Until then the test advances the clock with the
autotest `warp` (the original `WarpGameTime`, events processed) and ends the
game start with `landed`, which is what the first entry into the tactical
screen does after the helicopter drop.

Build: `retro68/build-german-debug`, script `tests/autotest/phase3-time.txt`
(`seed 1`), PowerBook G3 Lombard, Mac OS 9.2.2, **full screen**
(`display_mode=switch`): `result=pass`, 16 shots, 223 s. The host build
(`tools/regress.sh`) gives the same pictures.

| Step | Game time | Result |
|---|---|---|
| Gus, AIM, one week, no gear ($42,900 incl. medical deposit) | day 1, 01:00 | money taken, "Transit" |
| warp 7 h: `EVENT_DELAYED_HIRING_OF_MERC` | day 1, 08:00 | "Gus – Omerta, Trupp 1" |
| Insurance contract for Gus ($360) | day 1, 08:00 | "ist versichert", history entry |
| warp 2 days: Speck's e-mail (day 2 or 3 at 07:00, random) | day 3, 08:00 | e-mail "Eine neue Rekrutierungsalternative", M.E.R.C. bookmark |
| M.E.R.C.: Speck's video intro, open account, files | day 3 | Biff "nicht da" (daily random), Haywire hireable |
| Hire Haywire | day 3 | "kommt am 3. um ca. 19:00 am Zielort an (Sektor A9: Omerta)" |
| warp 1 day | day 4, 08:00 | team of two, both squad 1 in Omerta; history lists all hires |

![](powerbook-01-contract.png) ![](powerbook-02-arrived.png)
![](powerbook-03-ins_confirm.png) ![](powerbook-04-speck.png)
![](powerbook-05-merc.png) ![](powerbook-06-merc_hired.png)
![](powerbook-07-team_haywire.png) ![](powerbook-08-history.png)

The game's own pictures (front buffer). The real screen during a second
full-screen run (macdbg `screenshot`): 640x480 without menu bar, colours
right; the log shows "display switched to 640x480" and "display mode
restored" on quit.

![](powerbook-screen-fullscreen.png)

## Not compared with Windows

The Windows original cannot reach these states without the map screen's
time compression, and `winref` has no warp, so this milestone has no
reference pictures. The pages themselves (AIM, M.E.R.C., insurance, e-mail,
personnel) were compared in m3.1–m3.3.

## Known differences while Phases 4/5 are missing

- No sector is loaded, so the first merc lands with the north insertion
  instead of the helicopter, and his arrival quote starts; `warp` stops
  quotes afterwards, as entering the laptop from the map screen does.
- Still stand-ins on these paths: unhired mercs' daily improvement and
  deaths (Campaign.c), morale (Morale.c), merc paths (Strategic Pathing.c),
  the map screen's arrival list, town reputation and creature events.
