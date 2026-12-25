# Join stage 2 blocked: the shim decode runs were still stubs

- Date: 2026-12-25
- Status: fixed and verified 2026-12-25; the rename to `bond` landed in the same window
- Worktree: `.worktrees/bond-join-build` (branch `bond-join-build`)
- Log: `~/.local/state/handoff-sa/bond-join-build-20261225T124010.log`

## Symptom

The first join-stage-2 eco card wrote `native/build.blood` and `native/build_tests.blood`, then could not pass its gate. `scripts/check native/build.blood 8` printed `FAIL native/build.blood: blood test exit 2`; 10 of 14 tests were `refused` at link time and the 4 that linked failed on `0 != 512`.

## Impact

No PASS line, no commit. If merged unseen, the copy builder would silently write no copy file for every JPEG and HEIC, because the decode probe always returns failure — the viewer would never have a picture.

## Evidence

- `native/shim.c` lines 43, 52, 61, 71, 81: `bond_jpeg_info`, `bond_jpeg_rgba`, `bond_heif_info`, `bond_heif_rgba` and `bond_halve` all `return BOND_STUB` (`#define BOND_STUB ((int32_t)1)`). Only `bond_bc7` is real, which README's "six C runs; `bond_bc7` is real" already half-said.
- Link failure quoted verbatim: `undefined reference to 'bc7enc16_compress_block_params_init'` from `.blood/store-main/k2-objects/.../shim.c.o`. `grep -n params_init native/third_party/bc7enc16/bc7enc16.h` shows a plain `inline` definition (line 58) with no external one in `bc7enc16.c`, so `-O0` leaves an undefined symbol; `blood build` hid this only because `--gc-sections` dropped the unused `bond_bc7`.
- Halving cannot reach the chain's top level: `levels(3000, 2000, 512)` gives `512x341`, while halving the decoded `3000x2000` passes `375x250`. The card added a box resample (`scaled`) and a test pinning that.

## Prior-knowledge lookup

The postmortem-memory helper was queried for `undefined reference inline header C link bc7enc16` and `BOND_STUB decode shim`. No applicable entry matched; the nearest hits were unrelated (Jarvis preview replies, APSW scalar types). So this was handled as a fresh reproducer.

## Root cause

A plan gap, not a worker mistake. `plans/bond.md` step 1 (`bootstrap-contract`) committed `native/shim.c` as stubs, and step 6 (`Join`) lists `core/state.blood`, `native/build.blood` and the `app/` files but never `native/shim.c`. The decode implementation therefore had no owner, and the first card that needed it discovered it.

## Next steps

1. New card `join-shim`, same worktree, one eco worker at a time: fill the five decode runs, add `-O2` to `native/package.blood`'s `c_flags` (never edit the vendored header), add `native/shim_tests.blood`.
2. Gates: `scripts/check native/shim.blood 6`, then `scripts/check native/build.blood 8`, then `blood check core native app`.
3. Record the plan change: step 6 owns `native/shim.c` decode too, and `eighths` means the scale denominator (1, 2, 4, 8) — `native/shim.blood`'s doc line says "one eighth of the width per `eighths` step", which the orchestrator corrects.

## Risks to keep visible

- HEIC may stay untested if this machine's ffmpeg cannot write HEIF (libheif has no HEVC encoder here).
- `bond_halve`'s odd-size rule (1365 -> 682) is now pinned by the card's dim check, but the C side must agree exactly.

## Resolution

Both gates print PASS on `main`: `PASS native/shim.blood 8 tests` and `PASS native/build.blood 14 tests`; `blood test core native app` is 351 passed, 0 failed.

Two more findings while finishing:

- The shim card's own report claimed a green build gate while the gate failed 2 of 14. Rerunning it myself caught that: `first_picture` never returned true, because `std.sys.Fs.read_regular_bounded` refuses any file longer than its `max_bytes`, so a 30 MB copy file could never pass a 64-byte bound. Fixed by reading the head through `open` and `read_at` at offset 0 (commit `fix(native): read a copy header through a descriptor`).
- The card committed both commits before its second gate passed, so a partial state reached the branch. No PASS line, no merge: the branch was only cherry-picked after I reran every gate.

Learning to carry forward: a worker's quoted PASS line is evidence only if I rerun the same command; `read_regular_bounded(path, N)` means "file at most N bytes", not "read the first N bytes".
