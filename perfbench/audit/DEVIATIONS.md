# Round 1 deviation log

`PREREGISTRATION.md` is never edited after commit `4b64a33`, because its SHA-256 is published as a
public commitment. Its "Deviation log" section therefore stays at "None yet". Every departure from
the pre-registered plan, and every event the plan said must be logged, is recorded here instead.

## D1: simdjson build retry with a configuration-only flag (pb-002, pb-003)

- **Attempt 1** (both cases, 26 Nov 2026, about 15:44 and 15:46 UTC): the baseline build failed inside
  the repository's own fuzzer, `fuzz/main.cpp`. It uses `std::uint8_t` without `#include <cstdint>`,
  and gcc 13 no longer provides that header indirectly. The audit harness was not involved: it
  compiled at both commits during the pre-registration checks. Attempt 1's evidence bundles are kept
  as `pb-002-attempt1` and `pb-003-attempt1`.
- **Change:** `-DCMAKE_CXX_FLAGS=-include cstdint` was added to the configure step for pb-002 and
  pb-003. It applies identically to baseline and fix. It is a compiler flag, so it falls under the
  pre-registered build recipe rule. It edits no repository source and keeps the full test suite,
  fuzzers included.
- **Timing:** the change was made before any A/A or A/B measurement of either case existed, and
  attempt 2 ran only after every other case had finished, so no build overlapped a timing run.

## D2: no change for the Catch2 approval-test failures (pb-005, pb-006)

This is not a deviation. It records a fix that was **not** made, because the rule does not allow it.
In both cases, 3 of 4 CTest tests passed at the baseline. `ApprovalTests` failed because modern glibc
spells the `INFINITY` macro as `(__builtin_inff ())`, so Catch2's printed expression text no longer
matches the stored approval file. This is a cosmetic, environment-caused failure. The only way
around it would be to exclude or edit a test, and the pre-registered rule allows configuration
changes only. The verdict therefore stays **tests failed**, with this reason.

## D3: public timestamp posted after runs began

The commitment Gist (commit hash + SHA-256 of `PREREGISTRATION.md`) was prepared after pb-001 to
pb-003 had already finished. The local commit `4b64a33` is dated 21:11:16 IST, before the first run
started at 21:11:50 IST (15:41:50 UTC), but local commit dates can be edited. The Gist proves only
that the pre-registration has not changed since the Gist's own timestamp.

## D4: json build retry with the documented Catch no-signals macro (pb-008)

- **Attempt 1** (26 Nov 2026, about 16:00 UTC): the baseline build failed in the repository's own bundled copy of Catch
  (`test/thirdparty/catch/catch.hpp`). This is the same `SIGSTKSZ`/glibc ≥ 2.34 problem that the
  pre-registration already names for Catch2. Those were the only two compiler errors. The bundle is
  kept as `pb-008-attempt1`.
- **Change:** `-DCMAKE_CXX_FLAGS=-DCATCH_CONFIG_NO_POSIX_SIGNALS` was added to the configure step. It
  is the documented Catch config macro, applied to both commits, and it edits no source. It was made
  before any A/A or A/B measurement of pb-008, and attempt 2 ran after all other cases had finished.
