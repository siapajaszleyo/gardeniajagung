# CALC4PHYX

**SPM Physics, as a game you can play on a phone with no internet.**

CALC4PHYX started life as a terminal calculator (`CALC4PHYX.c`) that solved 56 SPM
Physics relationships symbol by symbol. This is that calculator rebuilt as a single,
offline HTML file: the same physics, wrapped in a Codex, quick drills, a full trial
paper, and a rank that goes up as you work.

Open it, tap a chapter, answer questions, and watch the formulas stop being things you
memorise and start being things you use.

**Play it now:** <https://siapajaszleyo.github.io/gardeniajagung/>

No install. No account. No network. Everything below runs from one file.

---

## The five screens

| Screen | What it is |
| --- | --- |
| **The Lab** | All 56 relationships, each solvable for **any** symbol. Pick a formula, pick the symbol you want, type the rest. |
| **Codex** | 13 chapter cards: the definition, the formula list, and the mistakes that quietly cost marks. |
| **Quick Battle** | 10 questions, 30 seconds each, combo scoring, explanation after every answer. |
| **The Paper** | 40 questions, 60 minutes, one sitting. Auto-hands-in at zero and marks it like an exam. |
| **Rank** | XP, levels, badges, and per-chapter mastery so you can see which chapter is actually weak. |

### The Lab

The heart of the original program. Instead of typing an expression, you choose what you
are solving for and fill in what you know:

```
F = ma          solve for  a
m = 4.0 kg
F = 18 N
->  4.5 m s^-2
```

Every solved formula also shows the working, with values substituted into the right
places, so the answer is something you can copy into a book rather than a number that
appeared from nowhere.

Guards are explicit. Divide by zero, a negative discriminant, a log of a non-positive
number, no real root — each returns a plain-English sentence instead of `NaN`,
`Infinity`, or a silently wrong answer.

### Quick Battle

Ten questions drawn from the whole syllabus, thirty seconds each. Answer fast and
correctly to build a combo; the timer bar is the real opponent. Miss one and you get
the explanation immediately, while the question is still on screen.

### The Paper

Forty questions, sixty minutes, no explanations until the end. Answer, flag what you
are unsure of, and hand in whenever you like — or let the clock hand it in for you.
The result page marks it section by section and lists every question you got wrong,
what you picked, what was right, and why.

### Rank

XP comes from real work, not from tapping:

- Quick Battle rewards accuracy plus speed, with a small completion bonus.
- The Paper pays out on score, with a bonus above 80%.
- Reading a chapter in the Codex pays once, the first time.
- A "Next move" card always points at your weakest chapter.

Eleven ranks, from **Novice** all the way to **CALC4PHYX**, and nine badges for the
things that are worth noticing: a clean sweep, a fast ten, a paper above 80, a chapter
completed.

---

## Controls

| Action | Keyboard |
| --- | --- |
| Answer | `1`–`4` or `A`–`D` |
| Solve / continue | `Enter` |
| Back | `Esc` |

All of it is also tap-only — the keyboard is a shortcut, never a requirement. Sound
effects can be muted from the speaker icon in the top right; the setting sticks.

The layout is built for a phone in portrait (down to 320 px wide) and scales up to
desktop without changing shape. Tap targets are at least 42 px.

---

## Offline, and where your progress lives

The file requests nothing from the network: no fonts, no images, no analytics, no CDN.
Put the phone in flight mode and it behaves exactly the same.

Progress is saved in the browser's `localStorage` under the key `calc4phyx.v1` — XP,
rank, badges, chapter mastery, mute state. That means:

- Progress is **per device and per browser**. Two phones are two separate saves.
- Clearing site data, or playing in a private window, wipes it.
- If storage is blocked, the game still runs; it just stops remembering.

There is a reset button on the Rank screen for a clean start.

---

## How to open it

**Android.** Save `calc4phyx.html`, then long-press it → *Open with* → Chrome. If there
is no *Open with* entry, type this into Chrome's address bar:

```
file:///sdcard/Download/calc4phyx.html
```

**iPhone / iPad.** Tap the GitHub Pages link at the top of this page — that is the
reliable route. Opening the file straight out of the Files app often shows the source
instead of running it; if you must, use an app with a built-in browser, or open it on a
computer.

**Computer.** Double-click the file, or drag it into a browser window.

---

## What is inside (physics)

Form 4 and Form 5, SPM Physics 4531 level: measurement, forces and motion, gravitation,
heat, waves, light and optics, electricity, electromagnetism, electronics, radioactivity,
and the rest of the 13 chapters. Each chapter ships its formulas, its notes, and its
questions.

Constants used throughout, matching the SPM data sheet:

| Constant | Value |
| --- | --- |
| `G` | 6.67 × 10⁻¹¹ N m² kg⁻² |
| `g` | 9.81 m s⁻² |
| `c` | 3.00 × 10⁸ m s⁻¹ |
| `h` | 6.63 × 10⁻³⁴ J s |

Answers are shown in standard form where the syllabus expects it —
`6.63 × 10⁻³⁴`, not `0.000000000000000000000000000000000663` — and accept a comma as a
decimal separator, because on a phone keyboard a comma is what you get.

---

## The origin: the C program

Before the HTML there was a terminal program, and it is kept here in `c/` — the whole
thing, 6,135 lines of C11, standard library only. Same syllabus, same five ideas, no
browser:

```
  PHYSICS 4531
  C A L C 4 P H Y X
  SPM Physics · Form 4 & Form 5
  ────────────────────────────────────────────────────────────────
  1   Calculator        any relationship, any symbol
  2   Learning Hub      the notes behind the numbers
  3   Quick Practice    ten questions, explained
  4   Exam Practice     a marked paper, sixty minutes
  5   Progress          your record
```

Build and run it:

```bash
cd c
make                 # cc -std=c11 -O2 -Wall -Wextra -o calc4phyx CALC4PHYX.c
./calc4phyx          # colour
./calc4phyx --plain  # no escape codes, for logs and odd terminals
./calc4phyx --reset  # clear saved progress
```

It writes progress to `~/.calc4phyx/profile.dat` — the same XP, badges and chapter
mastery the browser version keeps in `localStorage`, just in a file. Compiles clean
under `gcc 16.1.1` with `-Wall -Wextra` and needs no `-lm`: the solvers are written out
longhand rather than leaning on `math.h`.

The port kept its shape. The C engine deliberately knows nothing about the screen —
every solver takes numbers and returns a number — which is why the same 56 relationships
and the same guards (divide by zero, negative discriminant, no real root) moved into
`src/engine.js` without being redesigned. What the browser added is the part a terminal
is bad at: touch targets, per-question timing bars, review screens, and sound.

## Repository layout

```
calc4phyx.html        the game — this is the file you open and share
index.html            redirect, so the Pages link lands on the game
c/CALC4PHYX.c         the original terminal program
c/Makefile            builds it with make
src/head.html         page shell and all CSS
src/engine.js         maths kit, 56 solvers, formatting, working lines
src/data-formulas-a.js  chapters + Form 4 formulas
src/data-formulas-b.js  Form 5 formulas
src/data-notes.js       Codex notes
src/data-questions.js   66 questions with explanations
src/app.js            screens, navigation, XP, battles, exam, keyboard
src/tail.html         closing tags
build.sh              concatenates src/ into calc4phyx.html
```

`calc4phyx.html` is generated: edit `src/`, then run `./build.sh`. The order of the
files inside `build.sh` matters — the data and engine load before `app.js` runs.

```bash
./build.sh            # writes calc4phyx.html and checks the JS parses
```

There is no package manager, no bundler, and no dependency. `build.sh` needs `bash` and
`node` (the latter only to syntax-check the concatenated script).

---

## Credits

Physics content follows the Malaysian SPM Physics (4531) syllabus and data sheet. The
original terminal program was written in C; this version is a from-scratch HTML/JS port
with the maths, wording, questions, and game layer built around it.

Built to be shared. Send the single file to a friend and it works on their phone too.
