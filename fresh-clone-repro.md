# Fresh-copy reproduction transcript

Performed 2026-12-13. The pack was copied to a fresh directory
(`/tmp/fresh-pack`) and every check rerun there. Deterministic
outputs (inventory, sizes, verdicts) must match byte-for-byte /
line-for-line; timing values are machine-specific and are compared
by structure and verdict only, never by exact microseconds.

## 1. Manifest verification in the fresh copy

```
$ python3 scripts/verify_digests.py
digests_ok: 13 digests_bad: 0
DIGESTS: OK
```

(13 files at transcript time; `fresh-clone-repro.md` itself was
added afterwards and the manifest regenerated — rerun the command
to verify the final count.)

## 2. Inventory rerun — byte-identical

```
$ python3 scripts/inventory.py <pinned-postfiatd-checkout> > /tmp/inv2.log
$ diff outputs/inventory.log /tmp/inv2.log && echo INVENTORY_BYTE_IDENTICAL
INVENTORY_BYTE_IDENTICAL
```

Verdict lines: `postfiatd_head: 0085a1ff885d6a446369cf73a4430f75af22be55`,
`lattice_term_hits: 0`, `lattice_code_present: NO`, `INVENTORY: OK`.

## 3. Benchmark smoke rerun (scale 50)

```
$ LIBOQS_BUILD=<liboqs-0.16.0-build> python3 scripts/run_benchmarks.py 50
smoke_exit:0
round_trip: OK            (6 of 6 parameter sets)
sizes_bytes: public_key=1312 secret_key=2560 signature=2420
sizes_bytes: public_key=1952 secret_key=4032 signature=3309
sizes_bytes: public_key=2592 secret_key=4896 signature=4627
sizes_bytes: public_key=800 secret_key=1632 ciphertext=768 shared_secret=<redacted>
sizes_bytes: public_key=1184 secret_key=2400 ciphertext=1088 shared_secret=<redacted>
sizes_bytes: public_key=1568 secret_key=3168 ciphertext=1568 shared_secret=<redacted>
ALL_CHECKS: OK
peak_child_rss_kib: 32568
```

Sizes and verdicts match `outputs/benchmark.log` exactly; timing
rows differ as expected on a shared-CPU machine (see findings F6).

## 4. Missing-dependency path stays honest

```
$ python3 scripts/run_benchmarks.py 50
liboqs_build: absent
UNMEASURED: liboqs static library not found at vendor/liboqs/build/lib/liboqs.a (set LIBOQS_BUILD or build pinned liboqs 0.16.0; see README). No timing numbers are reported without the library.
unmeasured_exit:2
```

## CI equivalence

`.github/workflows/ci.yml` performs the same four checks on a
clean ubuntu-24.04 runner, building pinned liboqs 0.16.0
(commit `5a1a854b0dc9f2141bdc771c555ee60c37950183`) and fetching
pinned postfiatd itself. No pip packages are required; scripts
are Python stdlib + a C compiler.
