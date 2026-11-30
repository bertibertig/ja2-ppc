# m3.6 — Phase 3 exit: sites and IMP against Windows (2026-11-30)

All laptop sites and the BSE/IMP character test run on the PowerBook as on
the Windows original (GOG 1.12.1 under Wine, `tools/winref.sh run` with the
same scripts). Phase 3 is done; time passing and arrivals were m3.5.

Build: `retro68/build-german-debug`. Scripts: `tests/autotest/phase3-sites.txt`
(links, Bobby Ray, funeral, florist, insurance) and the new
`tests/autotest/phase3-imp.txt` (IMP from Psych Pro's e-mail to the hired
merc, then the BSE results e-mail on day 3). PowerBook G3 Lombard, Mac OS
9.2.2: both `result=pass`. Host regression (`tools/regress.sh`): 7 of 7.

## Against Windows

| Screen | Match |
|---|---|
| Links, funeral, florist, gallery, order form, insurance pages, "only A.I.M. mercs" notice | 100 % |
| Insurance contract | 99.9 % |
| Bobby Ray | 99.4 %: blinking warning lights and tape, another animation frame |
| IMP: e-mail, BSE site, code, member form, main page, quiz, attributes, portrait, voice, confirmation | 100 % (11 screens) |
| IMP merc in personnel | 99.9 %: the two skills are rolled (`Random` in IMP Compile Character.c) |
| BSE results e-mail (day 3) | Mac only: Windows cannot pass time in the laptop |

`IMP.dat` (724 bytes), written by the PowerBook and by Windows for the same
answers, differs in 4 bytes only, all from the game's own dice: the two
skills (`bSkillTrait`, `bSkillTrait2`) and the steel helmet
(`PreRandom( 100 ) < bWisdom`, `bInvNumber[0]`/`inv[0]`). Every other byte,
the swapped 16- and 32-bit fields included, is identical: the
little-endian write (`SwapMercProfileLE`) is right.

![](powerbook-01-psych.png) ![](powerbook-02-bse.png)
![](powerbook-03-form.png) ![](powerbook-04-main4.png)
![](powerbook-05-confirm.png) ![](powerbook-06-personnel.png)
![](powerbook-07-bse_results.png)

Windows | PowerBook | differences (IMP merc, skills rolled):

![](compare-ref-personnel.png)

Windows | PowerBook | differences (Bobby Ray, animation frame):

![](compare-ref-bobby.png)

## Why the IMP shots never compared (the 36 % of m3.3)

Up to m3.5, `phase3-sites.txt` went on after the insurance contract page
without confirming its "Ihre Söldner kommen nicht in Betracht" notice. That
box is modal, so every later click (IMP, the e-mails after the warp,
M.E.R.C.) hit it, on Windows as on the Mac; the shots named after IMP pages
showed the insurance page, and the matching percentages compared two
equally stuck runs.
The sites script now confirms the notice and ends; IMP is its own script on
a new game, and the later days are `phase3-time.txt` (m3.5).

## Not compared

- M.E.R.C., Speck's e-mail and arrivals (m3.5): Windows needs the map
  screen to pass time.
- The broken-link page: shown only when the M.E.R.C. server has gone down
  later in the game (`fMercSiteHasGoneDownYet`).
