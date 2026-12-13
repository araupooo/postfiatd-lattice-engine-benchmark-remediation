# Lattice-engine benchmarking and remediation pack

Commit-pinned benchmark and side-channel review of the ML-DSA
(FIPS 204) and ML-KEM (FIPS 203) hot paths relevant to postfiatd,
measured 2026-12-13.

## Headline result

The pinned postfiatd tree contains **no ML-DSA or ML-KEM code at
all**. The only signature schemes present are secp256k1 ECDSA and
Ed25519. The lattice numbers in this pack therefore characterise
liboqs 0.16.0, the candidate integration library an ML-DSA/ML-KEM
integration would call — they are not measurements of code in the
daemon today. That distinction is the pack's central finding, and
every claim is labelled accordingly in `claim-evidence-index.md`.

- Pinned source: postfiatd commit
  `0085a1ff885d6a446369cf73a4430f75af22be55`
  (https://github.com/postfiatorg/postfiatd)
- Candidate library: liboqs 0.16.0, commit
  `5a1a854b0dc9f2141bdc771c555ee60c37950183`
  (https://github.com/open-quantum-safe/liboqs)
- Standards: FIPS 203 (ML-KEM), FIPS 204 (ML-DSA), NIST, 2024-08-13.

## Measured medians (run 1, 2026-12-13, x86_64, machine-specific)

| Parameter set | keypair | sign / encaps | verify / decaps |
|---|---|---|---|
| ML-DSA-44 | 27.9 µs | 75.1 µs sign | 29.3 µs verify |
| ML-DSA-65 | 48.3 µs | 120.8 µs sign | 47.6 µs verify |
| ML-DSA-87 | 69.7 µs | 144.5 µs sign | 69.6 µs verify |
| ML-KEM-512 | 9.7 µs | 10.8 µs encaps | 11.9 µs decaps |
| ML-KEM-768 | 15.3 µs | 15.9 µs encaps | 18.6 µs decaps |
| ML-KEM-1024 | 19.6 µs | 20.9 µs encaps | 25.1 µs decaps |

Full distributions (n, min, mean, median, p95, max), sizes,
round-trip and tamper verdicts, and peak RSS (32,340 KiB run 1;
32,772 KiB run 2) are in the unedited logs under `outputs/`.
Verify is the ledger hot path: ML-DSA-65 verify at ~48 µs median
is roughly an order of magnitude above Ed25519-class verify, and
the 3,309-byte signature (vs 64 bytes) is the larger integration
cost. Both statements are quantified in
`docs/findings-remediation.md`; the Ed25519 comparison figure is
labelled ESTIMATE there because it was not measured in this pack.

## Layout

- `docs/source-inventory.md` — pinned inventory, file:line
- `docs/findings-remediation.md` — severity-ranked findings
- `claim-evidence-index.md` — every claim mapped to evidence
- `scripts/inventory.py` — deterministic inventory (stdlib only)
- `scripts/bench_lattice.c`, `scripts/bench_common.h` — harness
- `scripts/run_benchmarks.py` — compile+run, or honest UNMEASURED
- `scripts/verify_digests.py` — SHA256SUMS verification
- `outputs/` — unedited logs from 2026-12-13
- `fresh-clone-repro.md` — fresh-copy reproduction transcript
- `SHA256SUMS`, `manifest.json` — full SHA-256 manifests
- `.github/workflows/ci.yml` — clean-runner CI

## Reproduce

```sh
python3 scripts/verify_digests.py
# inventory against a pinned checkout:
git clone https://github.com/postfiatorg/postfiatd
git -C postfiatd checkout 0085a1ff885d6a446369cf73a4430f75af22be55
python3 scripts/inventory.py postfiatd
# benchmarks: build pinned liboqs, then run
git clone --depth 1 --branch 0.16.0 \
  https://github.com/open-quantum-safe/liboqs scripts/vendor/liboqs
cmake -S scripts/vendor/liboqs -B scripts/vendor/liboqs/build \
  -DOQS_MINIMAL_BUILD="KEM_ml_kem_512;KEM_ml_kem_768;KEM_ml_kem_1024;SIG_ml_dsa_44;SIG_ml_dsa_65;SIG_ml_dsa_87" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build scripts/vendor/liboqs/build -j4
python3 scripts/run_benchmarks.py        # full
python3 scripts/run_benchmarks.py 50     # smoke
```

Without a liboqs build, `run_benchmarks.py` prints UNMEASURED with
the exact missing dependency and exits 2. It never fabricates
numbers. Deterministic outputs (inventory, sizes, verdicts) are
byte-identical on rerun; timings are machine-specific and will
differ — compare structure and verdicts, not exact microseconds.
