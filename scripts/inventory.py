#!/usr/bin/env python3
"""Deterministic source inventory of signature/KEM hot paths in a
postfiatd checkout. Usage: inventory.py <checkout-dir>
Prints the pinned HEAD, lattice-term search verdict, KeyType enum,
and the verify/sign call sites with file:line. Output is sorted and
byte-identical for a given commit. Stdlib only.
SPDX-License-Identifier: MIT
"""
import subprocess, sys

def git(repo, *args):
    r = subprocess.run(["git", "-C", repo, *args],
                       capture_output=True, text=True)
    return r.returncode, r.stdout.strip()

def main():
    repo = sys.argv[1]
    rc, head = git(repo, "rev-parse", "HEAD")
    if rc != 0:
        print("FATAL: not a git checkout:", repo); return 1
    print("postfiatd_head:", head)
    pat = r"ml-?dsa|dilithium|ml-?kem|kyber|liboqs|sphincs|falcon|slh-dsa|post.?quantum"
    rc, out = git(repo, "grep", "-niE", pat)
    hits = [l for l in out.splitlines() if l]
    print("lattice_term_hits:", len(hits))
    for h in sorted(hits):
        print("  hit:", h)
    print("lattice_code_present:", "YES" if hits else "NO")
    rc, out = git(repo, "grep", "-n", "-A", "3", "enum class KeyType")
    print("keytype_enum:")
    for l in out.splitlines():
        print(" ", l)
    for label, pat2 in [
        ("verify_callsites", r"secp256k1_ecdsa_verify|ed25519_sign_open"),
        ("sign_callsites", r"secp256k1_ecdsa_sign\(|ed25519_sign\("),
        ("publickey_type_dispatch", r"publicKeyType\(Slice"),
        ("secret_erasure", r"secure_erase\(buf"),
        ("memcmp_equality", r"std::memcmp"),
    ]:
        rc, out = git(repo, "grep", "-nE", pat2, "--", "src", "include")
        lines = sorted(l for l in out.splitlines() if l)
        print(f"{label}: {len(lines)}")
        for l in lines:
            print(" ", l)
    print("INVENTORY: OK")
    return 0

if __name__ == "__main__":
    sys.exit(main())
