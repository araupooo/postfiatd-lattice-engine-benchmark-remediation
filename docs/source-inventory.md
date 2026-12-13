# Source inventory — pinned postfiatd

Pinned commit: `0085a1ff885d6a446369cf73a4430f75af22be55`
(2026-10-10, merge of upstream-hardening-1.0.9).
Method: `scripts/inventory.py` (`git grep` over tracked files of a
local checkout of the pinned commit; line numbers verified locally
with `grep -n`). Unedited output: `outputs/inventory.log`.

## Lattice code present: none

Search pattern
`ml-?dsa|dilithium|ml-?kem|kyber|liboqs|sphincs|falcon|slh-dsa|post.?quantum`
over all tracked files: **0 hits**. There is no ML-DSA, ML-KEM,
Dilithium, Kyber, or liboqs code, dependency, or documentation in
the pinned tree. Any lattice hot path is therefore a future
integration, and this pack benchmarks the candidate library
(liboqs 0.16.0) rather than daemon code. [FAKTA: outputs/inventory.log]

## Signature schemes actually present

`include/xrpl/protocol/KeyType.h:28-31`:

```cpp
enum class KeyType {
    secp256k1 = 0,
    ed25519 = 1,
};
```

Dispatch is by 33-byte public-key prefix:
`src/libxrpl/protocol/PublicKey.cpp:224` `publicKeyType(Slice)`
(0xED → ed25519, 0x02/0x03 → secp256k1, otherwise nullopt). A
lattice key (ML-DSA-65 public key = 1,312–2,592 bytes) cannot be
represented in this dispatch or in the fixed-size public-key type
without a wire-format change. [FAKTA: inventory.log; sizes in
outputs/benchmark.log]

## Verify hot path (per transaction / validation)

- `src/libxrpl/protocol/PublicKey.cpp:289` `verify(...)` — entry
- `src/libxrpl/protocol/PublicKey.cpp:239` `verifyDigest(...)`
- `src/libxrpl/protocol/PublicKey.cpp:275,281`
  `secp256k1_ecdsa_verify(...)`
- `src/libxrpl/protocol/PublicKey.cpp:311` `ed25519_sign_open(...)`
- `src/libxrpl/protocol/PublicKey.cpp:172` `ed25519Canonical(...)`
  — early-exit lexicographic S < order check (public data only)
- Callers include `src/libxrpl/protocol/STTx.cpp:433,532`

## Sign path

- `src/libxrpl/protocol/SecretKey.cpp:256` `sign(...)`
- `src/libxrpl/protocol/SecretKey.cpp:230` `signDigest(...)`
- `src/libxrpl/protocol/SecretKey.cpp:237,275`
  `secp256k1_ecdsa_sign(...)` with RFC 6979 deterministic nonce
- `src/libxrpl/protocol/SecretKey.cpp:265` `ed25519_sign(...)`

## Secret handling / comparison sites (side-channel review input)

- `secure_erase` on secret buffers:
  `src/libxrpl/protocol/SecretKey.cpp:53,111,170,304`,
  `src/libxrpl/protocol/Seed.cpp:46,71`;
  implementation `src/libxrpl/crypto/secure_erase.cpp:29`
- `std::memcmp` equality (early-exit, not constant-time):
  `include/xrpl/protocol/SecretKey.h:104`,
  `include/xrpl/protocol/PublicKey.h:141`,
  `include/xrpl/basics/Buffer.h:228`,
  `include/xrpl/basics/Slice.h:213`
  (plus two test sites and a zero-hash check in nodestore codec)

## Candidate-library sizes (measured, liboqs 0.16.0)

From `outputs/benchmark.log` (2026-12-13): ML-DSA-44 pk/sk/sig =
1312/2560/2420 B; ML-DSA-65 = 1952/4032/3309 B; ML-DSA-87 =
2592/4896/4627 B; ML-KEM-512 pk/sk/ct = 800/1632/768 B;
ML-KEM-768 = 1184/2400/1088 B; ML-KEM-1024 = 1568/3168/1568 B;
shared secret 32 B in all ML-KEM sets. These match FIPS 203/204
parameter tables. [FAKTA: benchmark.log; FIPS 203/204]
