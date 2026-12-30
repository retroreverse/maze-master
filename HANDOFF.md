# Maze Master, 1995-02-23 (The Major BBS 6 DOS) / maze-master-dos: HANDOFF (2026-12-23)

**Status: byte-identical.** `TTIMAZE.DLL` is TLINK's own output, 27,285 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `8e267d76380f80e025eb089b9ed4e2813ae0228bbb317a61ac0584f6e29c4e47`.

    python3 build.py        # deletes obj/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

Archive (only read): `2 Modules/Games/Maze Master/Maze Master unknown (1995-02-23) DOS.zip`, unpacked with `unzip`.

| Segment | Size, original/built | Data bytes that differ | Relocations | That differ |
|---|---|---|---|---|
| header and NE tables | 512 | 0 | | |
| 1 code, Phar Lap start-up | 424/424 | 0 | 12/12 | 0 |
| 2 code, `TTIMAZE.C` | 12,874/12,874 | 0 | 799/799 | 0 |
| 3 code, `MAZENTER.C` | 522/522 | 0 | 41/41 | 0 |
| 4 data, `TTIMAZE.C` | 3,811/3,811 | 0 | 5/5 | 0 |
| 5 data, `MAZENTER.C` | 21/21 | 0 | 0/0 | 0 |
| 6 data, start-up | 149/149 | 0 | 0/0 | 0 |
| 7 data, no file content | 0/0 | 0 | 0/0 | 0 |

## Files

- `SRC/TTIMAZE.C` (53 functions), `SRC/MAZENTER.C` (3 functions), `SRC/MAZE.H`, `SRC/TTIMAZE.DEF`: the game, in C, no
  inline assembly. The sources are UTF-8, so the walls of the maze are readable; `prepare.py` writes them to `obj/` in
  code page 437 with DOS line ends, which is what the compiler reads.
- `SRC/LICENSE.H`: the activation check, included by `MAZENTER.C`. Its constants were read from the released DLL.
  **Do not publish or commit it.** The same goes for `TTIMAZE.DLL`, `ref/` and `obj/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader).
- `analysis/`: `view.py` lists the original, `brief.py` shortens that list, `fdiff.py` compares function by function;
  none shows the activation check. `masked.py` shows the check's shape, with its constants hidden.

The message numbers (`TTIMAZE.H`) come from the release's `TTIMAZE.MSG`, through the SDK's `BBSMSX`.

## Toolchain (the same as Hearts and Horse Track)

All vendor tools, run in DOSBox Staging from the read-only kit `research/point-patches-fromtag/work/td/build/drive`.

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n`, `.DEF` without `EXPORTS` |
| Start-up object | Phar Lap 286 `C0PHDLL.OBJ` (`6a22aed8ab93`) |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches and `-g255`.
Other Borland versions were not tried.

## What is certain and what is not

The match proves code and data, not names, comments, layout or file names. That there were two source files follows
from the two code segments. Some spellings only follow the compiler: the variable `number` that serves twice in
`prepare_games`, the `while (1)` in `can_dig`, the `if` around the loop in `reset_scores`.

## Found in the original, and kept

- `leave_game` calls `redraw_place` with row and column swapped.
- `join_game` tests `!(usaptr->ansifl)&ANSON`, so any ANSI flag will do, not only "ANSI on".
- `is_occupied` returns the place of the other player in the variable that also holds the brightness of a colour.
- `put_mark` uses an unset index if the user has no place in the game.
- `corners` is filled and never read; `do_nothing` is empty and never called.
- The messages `YOUWIN`, `THANKY`, `ERASE` and `WELBAK` are never shown.
- Like BBSopoly's and Horse Track's, the activation check has a second way in for certain user-IDs before a fixed date.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing
was committed.
