// Checks that what OpenSSL makes, Apple reads, and the other way round, also in the Secure Enclave.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define DECLARE(P)                                                                                                     \
    int64_t P##new_key(uint8_t *, size_t);                                                                             \
    int64_t P##sign(uint32_t, const uint8_t *, size_t, const uint8_t *, size_t, uint8_t *, size_t);                    \
    int32_t P##verify(const uint8_t *, size_t, const uint8_t *, size_t, const uint8_t *, size_t);                      \
    int64_t P##hash(const uint8_t *, size_t, uint8_t *, size_t);                                                       \
    int64_t P##seal(const uint8_t *, size_t, const uint8_t *, size_t, uint8_t *, size_t);                              \
    int64_t P##open(uint32_t, const uint8_t *, size_t, const uint8_t *, size_t, uint8_t *, size_t);
DECLARE(apple_)
DECLARE(ossl_)
int64_t apple_new_enclave_key(uint8_t *, size_t);
int64_t apple_enclave_public(const uint8_t *, size_t, uint8_t *, size_t);
static int bad;
#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); bad++; } } while (0)
#define PAIR(A, B)                                                                                                     \
    CHECK(A##new_key(key, sizeof key) == 97);                                                                          \
    n = A##sign(0, key, 97, msg, len, sig, sizeof sig);                                                                \
    CHECK(n > 0 && B##verify(key, 65, msg, len, sig, n) == 1);                                                         \
    n = B##sign(0, key, 97, msg, len, sig, sizeof sig);                                                                \
    CHECK(n > 0 && A##verify(key, 65, msg, len, sig, n) == 1);                                                         \
    sig[n / 2] ^= 1;                                                                                                   \
    CHECK(B##verify(key, 65, msg, len, sig, n) == 0);                                                                  \
    n = A##seal(key, 65, msg, len, box, sizeof box);                                                                   \
    CHECK(n == (int64_t)len + 81 && B##open(0, key, 97, box, n, out, sizeof out) == (int64_t)len);                     \
    CHECK(memcmp(out, msg, len) == 0);                                                                                 \
    box[70] ^= 1;                                                                                                      \
    CHECK(B##open(0, key, 97, box, n, out, sizeof out) == -1);
int main(void) {
    static uint8_t msg[5000], box[6000], out[6000];
    uint8_t key[1024], sig[1024], handle[1024], public[65];
    int64_t n;
    for (size_t i = 0; i < sizeof msg; i++) msg[i] = (uint8_t)(i * 7);
    for (int round = 0; round < 200; round++) {
        size_t len = 1 + (size_t)round * 24;
        PAIR(apple_, ossl_)
        PAIR(ossl_, apple_)
        CHECK(apple_hash(msg, len, sig, 32) == 32 && ossl_hash(msg, len, out, 32) == 32 && memcmp(sig, out, 32) == 0);
    }
    int64_t h = apple_new_enclave_key(handle, sizeof handle);
    if (h < 0) {
        puts("no Secure Enclave here, so it wasn't tested");
    } else {
        CHECK(apple_enclave_public(handle, h, public, 65) == 65);
        n = ossl_seal(public, 65, msg, 97, box, sizeof box);
        CHECK(apple_open(1, handle, h, box, n, out, sizeof out) == 97 && memcmp(out, msg, 97) == 0);
        n = apple_sign(1, handle, h, msg, 97, sig, sizeof sig);
        CHECK(n > 0 && ossl_verify(public, 65, msg, 97, sig, n) == 1);
        puts("Secure Enclave opened what OpenSSL encrypted");
    }
    memset(public, 0, 65);
    public[0] = 4;
    CHECK(ossl_seal(public, 65, msg, 10, box, sizeof box) == -1);
    CHECK(ossl_verify(public, 65, msg, 10, sig, 70) == 0);
    puts(bad ? "FAILED" : "ok");
    return bad != 0;
}
