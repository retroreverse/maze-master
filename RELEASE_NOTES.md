# Release Notes — Maze Master (1995-02-23) — Worldgroup 3.x NT Port (`TTIMAZE.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `TTIMAZE.DLL` (28,672 bytes, exporting `_init__inimaz`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/TTIMAZE.DEF`, `nt/TTIMAZE.H`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalog:** Built `TTIMAZE.MCV` (5,469 bytes) from the original `TTIMAZE.MSG` using `WGSMSX.EXE`.
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `SRC/MAZE.H` and `SRC/TTIMAZE.C` keep the original MajorBBS 6 DOS `TTIMAZE.DLL` (27,285 bytes) 100% byte-identical (`cmp -s` exit 0).

## DOS vs NT Behavioral & Compatibility Choices

- **256-Line Safety:** Uses `usroff()` / `uacoff()` on Worldgroup 3.x NT instead of direct `user[]` array indexing or pointer arithmetic (`othusp++`).
- **Btrieve / DFA Compatibility:** `nt/wg3_compat.c` maps legacy DOS Btrieve calls (`opnbtv`, `setbtv`, `qeqbtv`, `gcrbtv`, `qhibtv`, `qprbtv`, `ghibtv`, `insbtv`, `updbtv`, `clsbtv`) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaQueryEQ`, `dfaAbsRec`, etc.), including safe scratch-buffer handling for `gcrbtv(NULL, 0)` in `save_winner()`.
- **Exact On-Disk Record Layout:** `struct player` uses `#pragma pack(push, 1)` with 16-bit `BTVINT` (`short`) fields on NT so the on-disk record remains exactly 100 bytes (`0x64`, `name[30]` at `+0x00`, 16-bit `wins` key at `+0x1E`), matching the original `TTIMAZE.VIR` / `TTIMAZE.DAT` Btrieve layout without conversion.
- **Ticker & Wrap-Safe Timing:** Maps `ticker` to `btuTicker()` (`brkthu.h`) and preserves 16-bit unsigned wrap-around arithmetic for `started` and elapsed/remaining race timers on NT.
- **Message Handle & Allocation:** Uses `HMCVFILE` for `messages` and `malloc` (`_galmalloc`) instead of `farmalloc` on Worldgroup 3.x NT.
- **CP437 Box-Drawing Glyphs:** `nt/build.py` transcodes the UTF-8 box-drawing glyphs in `SRC/TTIMAZE.C` to single-byte CP437 before invoking `BCC32`, preserving authentic 80-column ANSI maze rendering.
- **Win32 RNG:** Replaces the DOS `int86(0x21)` (`AH=2Ch`) clock read in `random_number()` with `clock()` on NT while preserving the original seed mixing formula.
- **Activation Check Preserved:** `is_activated()` in `SRC/LICENSE.H` is preserved verbatim from the original 1995-02-23 release.

## Built-vs-Copied Asset Manifest (`maze-master-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `TTIMAZE.DLL` | 28,672 | Freshly compiled from `SRC/TTIMAZE.C` + `SRC/MAZENTER.C` + `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) |
| `TTIMAZE.MCV` | 5,469 | Freshly compiled from `TTIMAZE.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original `Maze Master unknown (1995-02-23) DOS.zip` (`ttimaze.zip`)
| File | Size (bytes) | Purpose |
|---|---:|---|
| `TTIMAZE.MDF` | 311 | Worldgroup / MajorBBS module definition file |
| `TTIMAZE.MSG` | 8,276 | Message & configuration catalog source |
| `TTIMAZE.VIR` | 2,048 | Virgin Btrieve score database template (`TTIMAZE.DAT`) |
| `TTIMAZE.USR` | 454 | Online user manual / help text |
| `TTIMAZE.DOC` | 4,776 | Original sysop documentation |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `TTIMAZE.*` files in your Worldgroup server directory.
2. Unzip `maze-master-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (do not overwrite an existing `TTIMAZE.DAT` if upgrading an active installation).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options (`LIMIT1`–`LIMIT5`, `BAUDR1`–`BAUDR5`, and activation code `ACTCOD`), then add Maze Master to your menu tree and restart the BBS.
4. To reproduce the original unmodified DOS 1995-02-23 shipping binary, check out the frozen `byte-exact-1995-02-23` tag in this Git repository.
