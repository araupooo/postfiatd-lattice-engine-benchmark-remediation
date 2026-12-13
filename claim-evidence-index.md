# Claim–evidence index

Every substantive claim maps to a script output in `outputs/` or a
pinned primary source. Labels: [FAKTA] / [ESTIMASI] / [ANALISIS].

| # | Claim | Label | Evidence |
|---|---|---|---|
| C1 | Pinned postfiatd HEAD is 0085a1ff885d6a446369cf73a4430f75af22be55 | FAKTA | outputs/inventory.log line 1 (scripts/inventory.py) |
| C2 | 0 lattice-term hits; no ML-DSA/ML-KEM code in pinned tree | FAKTA | outputs/inventory.log (`lattice_term_hits: 0`) |
| C3 | KeyType = {secp256k1, ed25519} only | FAKTA | outputs/inventory.log; include/xrpl/protocol/KeyType.h:28-31 at pinned commit |
| C4 | Verify sites PublicKey.cpp:275,281,311; sign sites SecretKey.cpp:237,265,275 | FAKTA | outputs/inventory.log |
| C5 | secure_erase sites SecretKey.cpp:53,111,170,304, Seed.cpp:46,71 | FAKTA | outputs/inventory.log |
| C6 | memcmp equality sites SecretKey.h:104, PublicKey.h:141, Buffer.h:228, Slice.h:213 | FAKTA | outputs/inventory.log |
| C7 | ML-DSA sizes 1312/2560/2420, 1952/4032/3309, 2592/4896/4627 B | FAKTA | outputs/benchmark.log `sizes_bytes`; FIPS 204 |
| C8 | ML-KEM sizes 800/1632/768, 1184/2400/1088, 1568/3168/1568 B, ss 32 B | FAKTA | outputs/benchmark.log; FIPS 203 |
| C9 | ML-DSA median verify 29.3 / 47.6 / 69.6 µs (44/65/87), n=1000, run 2026-12-13 | FAKTA (machine-specific) | outputs/benchmark.log |
| C10 | ML-DSA median sign 75.1 / 120.8 / 144.5 µs, n=500, high p95 (rejection sampling) | FAKTA (machine-specific) | outputs/benchmark.log; FIPS 204 signing algorithm |
| C11 | ML-KEM-768 median encaps 15.9 µs, decaps 18.6 µs, n=1000 | FAKTA (machine-specific) | outputs/benchmark.log |
| C12 | Round-trip OK and tampered signature rejected, all ML-DSA sets | FAKTA | outputs/benchmark.log `round_trip/tamper_rejected: OK` |
| C13 | Tampered ML-KEM ciphertext implicitly rejected (different secret, no error), all sets | FAKTA | outputs/benchmark.log `tamper_implicit_rejection: OK`; FIPS 203 |
| C14 | Peak child RSS 32,340 KiB run 1, 32,772 KiB run 2 | FAKTA (machine-specific) | outputs/benchmark.log, benchmark-run2.log |
| C15 | Run-to-run median drift up to ~30% on sign (shared CPU) | FAKTA | benchmark.log vs benchmark-run2.log |
| C16 | liboqs 0.16.0 not recommended for production by upstream | FAKTA | liboqs README at commit 5a1a854b0dc9f2141bdc771c555ee60c37950183 |
| C17 | Ed25519/secp256k1 verify ranges quoted for context | ESTIMASI — UNMEASURED in this pack | docs/findings-remediation.md F2 |
| C18 | Signature bytes, not verify µs, are the binding integration cost | ANALISIS | C7+C9 arithmetic in findings F2 |
| C19 | memcmp on SecretKey is a low-bandwidth timing leak if attacker-triggerable | ANALISIS | C6; findings F5 |
| C20 | Constant-time behaviour of liboqs lattice ops | UNMEASURED | findings F5/UNMEASURED list |
| C21 | Daemon throughput with lattice signatures | UNMEASURED (no integration exists) | C2; findings UNMEASURED list |

Primary sources: FIPS 203 and FIPS 204 (NIST, 2024-08-13,
nvlpubs.nist.gov); postfiatd pinned commit above
(github.com/postfiatorg/postfiatd); liboqs 0.16.0 pinned commit
above (github.com/open-quantum-safe/liboqs).
