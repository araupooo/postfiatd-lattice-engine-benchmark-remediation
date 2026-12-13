# Findings and remediation — severity ranked

Labels: [FAKTA] verified with source/date/evidence; [ESTIMASI]
modelled or unmeasured number; [ANALISIS] interpretation.
Measurements: `outputs/benchmark.log` and `outputs/benchmark-run2.log`,
run 2026-12-13 on x86_64 (shared-CPU VM; medians/p95 are the
reportable statistics, max values show scheduler noise, e.g.
ML-DSA-44 verify max 3,522 µs vs median 29.3 µs in run 1).

## F1 — HIGH: no lattice code in the pinned daemon

[FAKTA] 0 lattice-term hits in postfiatd
`0085a1ff885d6a446369cf73a4430f75af22be55`; KeyType has exactly
secp256k1 and ed25519 (`include/xrpl/protocol/KeyType.h:28-31`,
`outputs/inventory.log`). There is nothing to optimise in-tree;
the work is an integration, with wire-format, storage, and
consensus consequences.
Remediation: treat ML-DSA adoption as a protocol change, not a
library swap: new KeyType value, variable-length public keys
(1,312–2,592 B vs 33 B), signature size 2,420–4,627 B vs 64–72 B,
amendment gating, and a hybrid transition period. Budget ledger
growth from measured sizes before choosing a parameter set.

## F2 — HIGH: verify cost and signature size dominate, not signing

[FAKTA] ML-DSA-65 median verify 47.6 µs (n=1000, p95 64.3 µs),
sign 120.8 µs (n=500, p95 349.5 µs — rejection sampling makes
signing the high-variance operation); ML-DSA-87 verify 69.6 µs.
[ESTIMASI] Ed25519 verify is typically ~30–60 µs in optimised
implementations and secp256k1 ECDSA verify ~50–100 µs; neither
was measured in this pack, so no exact ratio is claimed.
[ANALISIS] Per-transaction verify at ML-DSA-65 is affordable;
the binding constraints are signature bytes on the wire/ledger
(3,309 B, ~52× an Ed25519 signature) and worst-case sign latency
for validators that sign every ledger close.
Remediation: prefer ML-DSA-44 (verify 29.3 µs, sig 2,420 B) where
category-2 security suffices; batch/cache verification results
per transaction hash; set sign-path timeouts from p95, not median.

## F3 — MEDIUM: ML-KEM is cheap; integration risk is elsewhere

[FAKTA] ML-KEM-768 median encaps 15.9 µs, decaps 18.6 µs
(n=1000); ML-KEM-1024 decaps 25.1 µs. Tampered ciphertext
decapsulates to a different secret without error (implicit
rejection, FIPS 203) — `tamper_implicit_rejection: OK` for all
three sets.
Remediation: ML-KEM cost is not a blocker for peer-channel or
key-wrapping use; the risks are combiner design (use a
standardised hybrid combiner, not ad-hoc concatenation) and
never surfacing decaps failure as an oracle.

## F4 — MEDIUM: candidate library is not production-endorsed

[FAKTA] liboqs upstream states it is not recommended for
production or sensitive data (liboqs README, 0.16.0). The numbers
here characterise a candidate, not an approved dependency.
Remediation: before production, select a maintained,
audited implementation (or commission review of the exact pinned
liboqs build), pin it by commit, and re-run this harness against
the replacement; sizes/verdicts must stay identical, timings
re-baselined.

## F5 — MEDIUM: constant-time posture of existing paths

[FAKTA] Secret buffers are erased (`SecretKey.cpp:53,111,170,304`;
`Seed.cpp:46,71`). Equality for SecretKey/PublicKey/Buffer/Slice
uses early-exit `std::memcmp` (`SecretKey.h:104`,
`PublicKey.h:141`, `Buffer.h:228`, `Slice.h:213`).
`ed25519Canonical` (`PublicKey.cpp:172`) early-exits on public
signature data only.
[ANALISIS] memcmp on secret keys is a (low-bandwidth) timing
leak if an attacker can repeatedly trigger comparisons against a
secret and measure precisely; canonicality checks on public data
are not a leak. ML-DSA signing itself is rejection-sampling and
inherently variable-time in iteration count; ML-KEM decaps must
stay constant-time including the implicit-rejection branch —
liboqs aims for this, but this pack did not measure it.
Remediation: replace SecretKey equality with a constant-time
compare; document which comparisons touch secrets; for the
lattice integration, require constant-time decaps/verify evidence
from the chosen implementation and add dudect-style testing —
labelled UNMEASURED here.

## F6 — LOW: measurement environment noise

[FAKTA] Two full runs differ in medians by up to ~30% on sign
(ML-DSA-87 sign median 144.5 µs run 1, 190.2 µs run 2) on this
shared-CPU VM; peak RSS 32,340 / 32,772 KiB.
Remediation: re-baseline on isolated hardware before capacity
planning; report median+p95 with n, never max alone.

## UNMEASURED / unsupported

- Constant-time behaviour of liboqs ML-DSA/ML-KEM: UNMEASURED
  (no dudect/valgrind run in this pack).
- Ed25519/secp256k1 timings: UNMEASURED here (ESTIMASI above).
- Daemon-level throughput with lattice signatures: UNMEASURED
  (no integration exists to measure).
- Memory per operation beyond process peak RSS: UNMEASURED.
