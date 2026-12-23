// The same calls as in `security.c`, on OpenSSL, so that a license can also be made on Linux. What
// it signs and encrypts is what Apple's Security framework reads, and the other way round. There is
// no Secure Enclave here, so everything about a Mac's own key fails.
#include <limits.h>
#include <openssl/bn.h>
#include <openssl/core_names.h>
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/param_build.h>
#include <openssl/x509.h>
#include <stdint.h>
#include <string.h>

// So that `strip` can take the names out of an app. They would show where its checks are.
#pragma GCC visibility push(hidden)

#define PUBLIC 65
#define PRIVATE 32
#define TAG 16
// Apple uses AES-128 with this curve. The key and the nonce both come out of the key derivation.
#define AES_KEY 16
#define NONCE 16

// `bytes` is the public half, followed by the private one if there is one.
static EVP_PKEY *load(const uint8_t *bytes, size_t len, int private) {
    if (len != (private ? PUBLIC + PRIVATE : PUBLIC) || bytes[0] != 4) return NULL;
    EVP_PKEY *key = NULL;
    BIGNUM *secret = private ? BN_secure_new() : NULL;
    OSSL_PARAM_BLD *build = OSSL_PARAM_BLD_new();
    OSSL_PARAM *params = NULL;
    EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new_from_name(NULL, "EC", NULL);
    EVP_PKEY_CTX *check = NULL;
    // A number marked as secure makes OpenSSL wipe the copies it takes.
    if (!build || !ctx || (private && (!secret || !BN_bin2bn(bytes + PUBLIC, PRIVATE, secret)))) goto done;
    if (!OSSL_PARAM_BLD_push_utf8_string(build, OSSL_PKEY_PARAM_GROUP_NAME, "prime256v1", 0)) goto done;
    if (!OSSL_PARAM_BLD_push_octet_string(build, OSSL_PKEY_PARAM_PUB_KEY, bytes, PUBLIC)) goto done;
    if (secret && !OSSL_PARAM_BLD_push_BN(build, OSSL_PKEY_PARAM_PRIV_KEY, secret)) goto done;
    params = OSSL_PARAM_BLD_to_param(build);
    if (!params || EVP_PKEY_fromdata_init(ctx) <= 0) goto done;
    if (EVP_PKEY_fromdata(ctx, &key, private ? EVP_PKEY_KEYPAIR : EVP_PKEY_PUBLIC_KEY, params) <= 0) key = NULL;
    // Refuses a point that isn't on the curve, and halves that don't belong together.
    if (key) {
        check = EVP_PKEY_CTX_new_from_pkey(NULL, key, NULL);
        if (!check || (private ? EVP_PKEY_check(check) : EVP_PKEY_public_check(check)) <= 0) {
            EVP_PKEY_free(key);
            key = NULL;
        }
    }
done:
    EVP_PKEY_CTX_free(check);
    EVP_PKEY_CTX_free(ctx);
    OSSL_PARAM_free(params);
    OSSL_PARAM_BLD_free(build);
    BN_clear_free(secret);
    return key;
}

static int public_of(EVP_PKEY *key, uint8_t out[PUBLIC]) {
    size_t n = 0;
    return EVP_PKEY_get_octet_string_param(key, OSSL_PKEY_PARAM_PUB_KEY, out, PUBLIC, &n) == 1 && n == PUBLIC;
}

// Key agreement, then X9.63 key derivation over the sender's one-time public key.
static int derive(EVP_PKEY *mine, EVP_PKEY *theirs, const uint8_t once[PUBLIC], uint8_t out[AES_KEY + NONCE]) {
    uint8_t shared[PRIVATE], block[PRIVATE + 4 + PUBLIC], hash[32];
    size_t n = sizeof shared;
    unsigned int hashed = 0;
    int ok = 0;
    EVP_PKEY_CTX *ctx = EVP_PKEY_CTX_new_from_pkey(NULL, mine, NULL);
    if (ctx && EVP_PKEY_derive_init(ctx) > 0 && EVP_PKEY_derive_set_peer(ctx, theirs) > 0 &&
        EVP_PKEY_derive(ctx, shared, &n) > 0 && n == sizeof shared) {
        // One round of the hash is all that is needed for 32 bytes.
        const uint8_t counter[4] = {0, 0, 0, 1};
        memcpy(block, shared, PRIVATE);
        memcpy(block + PRIVATE, counter, 4);
        memcpy(block + PRIVATE + 4, once, PUBLIC);
        ok = EVP_Digest(block, sizeof block, hash, &hashed, EVP_sha256(), NULL) == 1 && hashed == AES_KEY + NONCE;
        if (ok) memcpy(out, hash, AES_KEY + NONCE);
    }
    OPENSSL_cleanse(shared, sizeof shared);
    OPENSSL_cleanse(block, sizeof block);
    OPENSSL_cleanse(hash, sizeof hash);
    EVP_PKEY_CTX_free(ctx);
    return ok;
}

int64_t blood_license_new_key(uint8_t *out, size_t room) {
    if (room < PUBLIC + PRIVATE) return -1;
    int64_t result = -1;
    BIGNUM *secret = NULL;
    EVP_PKEY *key = EVP_EC_gen("prime256v1");
    if (key && public_of(key, out) && EVP_PKEY_get_bn_param(key, OSSL_PKEY_PARAM_PRIV_KEY, &secret) == 1 &&
        BN_bn2binpad(secret, out + PUBLIC, PRIVATE) == PRIVATE)
        result = PUBLIC + PRIVATE;
    BN_clear_free(secret);
    EVP_PKEY_free(key);
    return result;
}

int64_t blood_license_new_enclave_key(uint8_t *out, size_t room) {
    (void)out, (void)room;
    return -1;
}

int64_t blood_license_enclave_public(const uint8_t *handle, size_t len, uint8_t *out, size_t room) {
    (void)handle, (void)len, (void)out, (void)room;
    return -1;
}

int64_t blood_license_sign(uint32_t enclave, const uint8_t *key, size_t key_len, const uint8_t *message,
                           size_t message_len, uint8_t *out, size_t room) {
    EVP_PKEY *k = enclave ? NULL : load(key, key_len, 1);
    if (!k) return -1;
    size_t n = room;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    int ok = ctx && EVP_DigestSignInit(ctx, NULL, EVP_sha256(), NULL, k) == 1 &&
             EVP_DigestSign(ctx, out, &n, message, message_len) == 1;
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(k);
    return ok ? (int64_t)n : -1;
}

// Returns 1 if the signature is right, and 0 for everything else.
int32_t blood_license_verify(const uint8_t *public, size_t public_len, const uint8_t *message, size_t message_len,
                             const uint8_t *signature, size_t signature_len) {
    EVP_PKEY *k = load(public, public_len, 0);
    if (!k) return 0;
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    int ok = ctx && EVP_DigestVerifyInit(ctx, NULL, EVP_sha256(), NULL, k) == 1 &&
             EVP_DigestVerify(ctx, signature, signature_len, message, message_len) == 1;
    EVP_MD_CTX_free(ctx);
    EVP_PKEY_free(k);
    return ok ? 1 : 0;
}

int64_t blood_license_hash(const uint8_t *bytes, size_t len, uint8_t *out, size_t room) {
    unsigned int n = 0;
    if (room < 32) return -1;
    return EVP_Digest(bytes, len, out, &n, EVP_sha256(), NULL) == 1 ? (int64_t)n : -1;
}

// The result is the one-time public key, the encrypted bytes and the tag.
int64_t blood_license_seal(const uint8_t *public, size_t public_len, const uint8_t *plain, size_t plain_len,
                           uint8_t *out, size_t room) {
    if (plain_len > INT_MAX || room < PUBLIC + TAG || room - PUBLIC - TAG < plain_len) return -1;
    uint8_t secret[AES_KEY + NONCE];
    int64_t result = -1;
    int n = 0, last = 0;
    EVP_PKEY *theirs = load(public, public_len, 0);
    EVP_PKEY *once = theirs ? EVP_EC_gen("prime256v1") : NULL;
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (once && ctx && public_of(once, out) && derive(once, theirs, out, secret) &&
        EVP_EncryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, NONCE, NULL) == 1 &&
        EVP_EncryptInit_ex(ctx, NULL, NULL, secret, secret + AES_KEY) == 1 &&
        EVP_EncryptUpdate(ctx, out + PUBLIC, &n, plain, (int)plain_len) == 1 && (size_t)n == plain_len &&
        EVP_EncryptFinal_ex(ctx, out + PUBLIC + n, &last) == 1 && last == 0 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, TAG, out + PUBLIC + plain_len) == 1)
        result = (int64_t)(PUBLIC + plain_len + TAG);
    OPENSSL_cleanse(secret, sizeof secret);
    EVP_CIPHER_CTX_free(ctx);
    EVP_PKEY_free(once);
    EVP_PKEY_free(theirs);
    return result;
}

int64_t blood_license_open(uint32_t enclave, const uint8_t *key, size_t key_len, const uint8_t *sealed,
                           size_t sealed_len, uint8_t *out, size_t room) {
    if (enclave || sealed_len < PUBLIC + TAG) return -1;
    size_t len = sealed_len - PUBLIC - TAG;
    if (len > INT_MAX || len > room) return -1;
    uint8_t secret[AES_KEY + NONCE], tag[TAG];
    int64_t result = -1;
    int n = 0, last = 0;
    memcpy(tag, sealed + PUBLIC + len, TAG);
    EVP_PKEY *mine = load(key, key_len, 1);
    EVP_PKEY *once = load(sealed, PUBLIC, 0);
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (mine && once && ctx && derive(mine, once, sealed, secret) &&
        EVP_DecryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, NONCE, NULL) == 1 &&
        EVP_DecryptInit_ex(ctx, NULL, NULL, secret, secret + AES_KEY) == 1 &&
        EVP_DecryptUpdate(ctx, out, &n, sealed + PUBLIC, (int)len) == 1 && (size_t)n == len &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, TAG, tag) == 1 &&
        EVP_DecryptFinal_ex(ctx, out + n, &last) == 1)
        result = (int64_t)len;
    // Nothing that wasn't checked may be used.
    if (result < 0) OPENSSL_cleanse(out, len);
    OPENSSL_cleanse(secret, sizeof secret);
    EVP_CIPHER_CTX_free(ctx);
    EVP_PKEY_free(once);
    EVP_PKEY_free(mine);
    return result;
}
