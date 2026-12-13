/* bench_lattice.c - ML-DSA (FIPS 204) and ML-KEM (FIPS 203) hot-path
 * benchmark against liboqs, the candidate integration library.
 *
 * Scope note: the pinned postfiatd tree contains no ML-DSA/ML-KEM code
 * (see docs/source-inventory.md), so these measurements characterise
 * the candidate library that an integration would call, not code
 * currently in the daemon. liboqs upstream does not recommend itself
 * for production use; that caveat is carried into the findings.
 *
 * Usage: bench_lattice [scale]   scale=1 full run (default),
 *        scale>1 divides every iteration count (smoke mode for CI).
 * Message/ciphertext inputs are fixed; keys are freshly generated.
 * Every parameter set checks round-trip correctness and that a
 * tampered signature / ciphertext does not verify / agree.
 * Timings are machine-specific; sizes and verdicts are deterministic.
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <oqs/oqs.h>
#include "bench_common.h"

static size_t scale = 1;
static void die(const char *w) { fprintf(stderr, "FATAL: %s\n", w); exit(1); }
static size_t iters(size_t full) { size_t n = full / scale; return n ? n : 1; }

static void bench_sig(const char *name)
{
    OQS_SIG *sig = OQS_SIG_new(name);
    uint8_t *pk, *sk, *signature, msg[64];
    size_t siglen = 0, i, nk = iters(200), ns = iters(500), nv = iters(1000);
    uint64_t *t = malloc(sizeof(uint64_t) * (nv > ns ? nv : ns));
    if (!sig || !t) die("OQS_SIG_new/malloc failed");
    pk = malloc(sig->length_public_key);
    sk = malloc(sig->length_secret_key);
    signature = malloc(sig->length_signature);
    if (!pk || !sk || !signature) die("malloc failed");
    memset(msg, 0x5a, sizeof(msg));

    printf("parameter_set: %s\n", name);
    printf("sizes_bytes: public_key=%zu secret_key=%zu signature=%zu\n",
           sig->length_public_key, sig->length_secret_key,
           sig->length_signature);
    if (OQS_SIG_keypair(sig, pk, sk) != OQS_SUCCESS) die("keypair");
    if (OQS_SIG_sign(sig, signature, &siglen, msg, sizeof(msg), sk)
            != OQS_SUCCESS) die("sign");
    if (OQS_SIG_verify(sig, msg, sizeof(msg), signature, siglen, pk)
            != OQS_SUCCESS) die("verify of valid signature failed");
    signature[0] ^= 1;
    if (OQS_SIG_verify(sig, msg, sizeof(msg), signature, siglen, pk)
            == OQS_SUCCESS) die("tampered signature verified");
    signature[0] ^= 1;
    printf("round_trip: OK\ntamper_rejected: OK\n");

    bench_print_header();
    for (i = 0; i < nk; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_SIG_keypair(sig, pk, sk) != OQS_SUCCESS) die("keypair loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("keypair", t, nk);
    if (OQS_SIG_sign(sig, signature, &siglen, msg, sizeof(msg), sk)
            != OQS_SUCCESS) die("sign pre-loop");
    for (i = 0; i < ns; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_SIG_sign(sig, signature, &siglen, msg, sizeof(msg), sk)
                != OQS_SUCCESS) die("sign loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("sign", t, ns);
    for (i = 0; i < nv; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_SIG_verify(sig, msg, sizeof(msg), signature, siglen, pk)
                != OQS_SUCCESS) die("verify loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("verify", t, nv);
    free(pk); free(sk); free(signature); free(t); OQS_SIG_free(sig);
}

static void bench_kem(const char *name)
{
    OQS_KEM *kem = OQS_KEM_new(name);
    uint8_t *pk, *sk, *ct, *ss_e, *ss_d, *ss_bad;
    size_t i, n = iters(1000);
    uint64_t *t = malloc(sizeof(uint64_t) * n);
    if (!kem || !t) die("OQS_KEM_new/malloc failed");
    pk = malloc(kem->length_public_key);
    sk = malloc(kem->length_secret_key);
    ct = malloc(kem->length_ciphertext);
    ss_e = malloc(kem->length_shared_secret);
    ss_d = malloc(kem->length_shared_secret);
    ss_bad = malloc(kem->length_shared_secret);
    if (!pk || !sk || !ct || !ss_e || !ss_d || !ss_bad) die("malloc failed");

    printf("parameter_set: %s\n", name);
    printf("sizes_bytes: public_key=%zu secret_key=%zu ciphertext=%zu "
           "shared_secret=%zu\n",
           kem->length_public_key, kem->length_secret_key,
           kem->length_ciphertext, kem->length_shared_secret);
    if (OQS_KEM_keypair(kem, pk, sk) != OQS_SUCCESS) die("keypair");
    if (OQS_KEM_encaps(kem, ct, ss_e, pk) != OQS_SUCCESS) die("encaps");
    if (OQS_KEM_decaps(kem, ss_d, ct, sk) != OQS_SUCCESS) die("decaps");
    if (memcmp(ss_e, ss_d, kem->length_shared_secret) != 0)
        die("round-trip shared secrets differ");
    ct[0] ^= 1;
    if (OQS_KEM_decaps(kem, ss_bad, ct, sk) != OQS_SUCCESS)
        die("decaps of tampered ciphertext errored (implicit rejection "
            "should return a pseudorandom secret, not an error)");
    if (memcmp(ss_e, ss_bad, kem->length_shared_secret) == 0)
        die("tampered ciphertext decapsulated to the real secret");
    ct[0] ^= 1;
    printf("round_trip: OK\ntamper_implicit_rejection: OK\n");

    bench_print_header();
    for (i = 0; i < n; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_KEM_keypair(kem, pk, sk) != OQS_SUCCESS) die("keypair loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("keypair", t, n);
    for (i = 0; i < n; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_KEM_encaps(kem, ct, ss_e, pk) != OQS_SUCCESS) die("encaps loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("encaps", t, n);
    for (i = 0; i < n; i++) {
        uint64_t t0 = bench_now_ns();
        if (OQS_KEM_decaps(kem, ss_d, ct, sk) != OQS_SUCCESS) die("decaps loop");
        t[i] = bench_now_ns() - t0;
    }
    bench_print_row("decaps", t, n);
    free(pk); free(sk); free(ct); free(ss_e); free(ss_d); free(ss_bad);
    free(t); OQS_KEM_free(kem);
}

int main(int argc, char **argv)
{
    const char *sigs[] = {"ML-DSA-44", "ML-DSA-65", "ML-DSA-87"};
    const char *kems[] = {"ML-KEM-512", "ML-KEM-768", "ML-KEM-1024"};
    size_t i;
    if (argc > 1) scale = (size_t)atol(argv[1]);
    if (scale == 0) scale = 1;
    OQS_init();
    printf("liboqs_version: %s\n", OQS_version());
    printf("scale: %zu\n", scale);
    for (i = 0; i < 3; i++) bench_sig(sigs[i]);
    for (i = 0; i < 3; i++) bench_kem(kems[i]);
    printf("ALL_CHECKS: OK\n");
    OQS_destroy();
    return 0;
}
