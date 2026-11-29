# JA2 PPC — working documents

Status, findings and plans of the Mac OS 8.6–9.2.2 PowerPC port. The
binding rules for working on the port are in `../AGENTS.md` and
`../CLAUDE.md`; these documents record what was learned and what comes next.

| File | Contents |
|---|---|
| [plan.md](plan.md) | Goal, architecture, what the newer PPC ports give back, rendering decision, phases with exit criteria, milestones, testing |
| [milestones/](milestones/) | One folder per milestone `mN.x`: machine, build, script, results (screenshots stay local: public repository) |
| [release-notes/](release-notes/) | Notes of each GitHub release (tag = milestone, e.g. `m3.4`) |
| [findings.md](findings.md) | Technical findings: what broke, why, how it was solved; measurements |
| [todo.md](todo.md) | Open work by category (playable, performance, polish, new features), "Start here" block |
| [playtest.md](playtest.md) | Playtests, bug reports, automatic tests, the playtest checklist (German) |
| [requirements.md](requirements.md) | Windows original vs. planned Mac requirements, measured values |

Older history (QuickDraw shell, renderer experiments) is in
`../resources/PORT_HISTORY.md`.

Last updated: 2026-11-29, m3.4 done and released; next milestone m3.5.
