# m3.3 — Laptop sites, IMP and later days (2026-10-29)

`6a6d291`: AIM links, Bobby Ray ("In Arbeit" until Drassen airport),
funeral, florist gallery and order, insurance pages, MERC, Speck's and the
BSE-results e-mails (days advanced with the autotest's `warp`), the IMP
questionnaire. `IMP.dat` is written little-endian.

Build: `retro68/build-german-debug`, script `tests/autotest/phase3-sites.txt`.

## PowerBook G3 Lombard (Mac OS 9.2.2)

Run 2026-10-29 14:57, `result=pass failures=0 shots=20`.

| | | |
|---|---|---|
| ![](powerbook-01-links.png) | ![](powerbook-02-bobby.png) | ![](powerbook-03-funeral.png) |
| ![](powerbook-04-gallery.png) | ![](powerbook-05-order.png) | ![](powerbook-06-ins.png) |
| ![](powerbook-07-ins_contract.png) | ![](powerbook-08-merc.png) | ![](powerbook-09-speck.png) |
| ![](powerbook-10-imp_main4.png) | ![](powerbook-11-imp_pers.png) | |

| Screen | Match against Windows |
|---|---|
| Links, funeral, insurance | 100 % |
| Insurance contract | 99.9 % |
| Bobby Ray | 99.4 % |
| IMP (from the form on) | 36 % on the PowerBook, 100 % on the host: the script drifts (docs/todo.md) |

Windows | PowerBook | differences (Bobby Ray):

![](compare-ref-bobby.png)
