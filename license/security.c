// Apple's Security framework, reduced to calls that take and fill plain buffers. It is C because
// Blood doesn't let a package that is fetched from Git follow pointers.
//
// Calls with an `out` return how many bytes they wrote to it, or -1 if they failed or it didn't fit.
#include <CommonCrypto/CommonDigest.h>
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <stdint.h>
#include <string.h>

// So that `strip` can take the names out of an app. They would show where its checks are.
#pragma GCC visibility push(hidden)

// Where the Secure Enclave's handle is kept among a key's attributes. Apple hasn't documented it.
#define HANDLE CFSTR("toid")

#define SIGNING kSecKeyAlgorithmECDSASignatureMessageX962SHA256
#define SEALING kSecKeyAlgorithmECIESEncryptionCofactorVariableIVX963SHA256AESGCM

static void drop(CFTypeRef o) {
    if (o) CFRelease(o);
}

static CFDataRef data(const uint8_t *bytes, size_t len) { return CFDataCreate(NULL, bytes, (CFIndex)len); }

// Copies `d` out and releases it.
static int64_t give(CFDataRef d, uint8_t *out, size_t room) {
    if (!d) return -1;
    CFIndex n = CFDataGetLength(d);
    int64_t result = -1;
    if (n >= 0 && (size_t)n <= room) {
        if (n > 0) memcpy(out, CFDataGetBytePtr(d), (size_t)n);
        result = n;
    }
    CFRelease(d);
    return result;
}

static CFMutableDictionaryRef dictionary(void) {
    return CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
}

static CFMutableDictionaryRef p256(void) {
    CFMutableDictionaryRef d = dictionary();
    int bits = 256;
    CFNumberRef size = CFNumberCreate(NULL, kCFNumberIntType, &bits);
    if (!d || !size) {
        drop(d);
        drop(size);
        return NULL;
    }
    CFDictionarySetValue(d, kSecAttrKeyType, kSecAttrKeyTypeECSECPrimeRandom);
    CFDictionarySetValue(d, kSecAttrKeySizeInBits, size);
    CFRelease(size);
    return d;
}

static SecKeyRef load(const uint8_t *bytes, size_t len, CFStringRef key_class) {
    CFMutableDictionaryRef d = p256();
    CFDataRef b = data(bytes, len);
    SecKeyRef key = NULL;
    if (d && b) {
        CFDictionarySetValue(d, kSecAttrKeyClass, key_class);
        key = SecKeyCreateWithData(b, d, NULL);
    }
    drop(b);
    drop(d);
    return key;
}

static SecKeyRef load_enclave(const uint8_t *handle, size_t len) {
    CFMutableDictionaryRef d = p256();
    CFDataRef h = data(handle, len);
    // The key never leaves the Secure Enclave, so there are no bytes of it to give.
    CFDataRef none = data(NULL, 0);
    SecKeyRef key = NULL;
    if (d && h && none) {
        CFDictionarySetValue(d, kSecAttrKeyClass, kSecAttrKeyClassPrivate);
        CFDictionarySetValue(d, kSecAttrTokenID, kSecAttrTokenIDSecureEnclave);
        CFDictionarySetValue(d, HANDLE, h);
        key = SecKeyCreateWithData(none, d, NULL);
    }
    drop(none);
    drop(h);
    drop(d);
    return key;
}

static SecKeyRef load_private(uint32_t enclave, const uint8_t *key, size_t len) {
    return enclave ? load_enclave(key, len) : load(key, len, kSecAttrKeyClassPrivate);
}

int64_t blood_license_new_key(uint8_t *out, size_t room) {
    CFMutableDictionaryRef d = p256();
    if (!d) return -1;
    SecKeyRef key = SecKeyCreateRandomKey(d, NULL);
    CFRelease(d);
    if (!key) return -1;
    CFDataRef bytes = SecKeyCopyExternalRepresentation(key, NULL);
    CFRelease(key);
    return give(bytes, out, room);
}

int64_t blood_license_new_enclave_key(uint8_t *out, size_t room) {
    SecAccessControlRef access = SecAccessControlCreateWithFlags(
        NULL, kSecAttrAccessibleAfterFirstUnlockThisDeviceOnly, kSecAccessControlPrivateKeyUsage, NULL);
    CFMutableDictionaryRef private = dictionary();
    CFMutableDictionaryRef d = p256();
    SecKeyRef key = NULL;
    if (access && private && d) {
        CFDictionarySetValue(private, kSecAttrIsPermanent, kCFBooleanFalse);
        CFDictionarySetValue(private, kSecAttrAccessControl, access);
        CFDictionarySetValue(d, kSecAttrTokenID, kSecAttrTokenIDSecureEnclave);
        CFDictionarySetValue(d, kSecPrivateKeyAttrs, private);
        key = SecKeyCreateRandomKey(d, NULL);
    }
    drop(d);
    drop(private);
    drop(access);
    if (!key) return -1;
    CFDictionaryRef found = SecKeyCopyAttributes(key);
    CFRelease(key);
    if (!found) return -1;
    CFTypeRef handle = CFDictionaryGetValue(found, HANDLE);
    int64_t n = -1;
    if (handle && CFGetTypeID(handle) == CFDataGetTypeID()) n = give(CFRetain(handle), out, room);
    CFRelease(found);
    return n;
}

int64_t blood_license_enclave_public(const uint8_t *handle, size_t len, uint8_t *out, size_t room) {
    SecKeyRef key = load_enclave(handle, len);
    if (!key) return -1;
    SecKeyRef public = SecKeyCopyPublicKey(key);
    CFRelease(key);
    if (!public) return -1;
    CFDataRef bytes = SecKeyCopyExternalRepresentation(public, NULL);
    CFRelease(public);
    return give(bytes, out, room);
}

int64_t blood_license_sign(uint32_t enclave, const uint8_t *key, size_t key_len, const uint8_t *message,
                           size_t message_len, uint8_t *out, size_t room) {
    SecKeyRef k = load_private(enclave, key, key_len);
    if (!k) return -1;
    CFDataRef m = data(message, message_len);
    CFDataRef signature = m ? SecKeyCreateSignature(k, SIGNING, m, NULL) : NULL;
    drop(m);
    CFRelease(k);
    return give(signature, out, room);
}

// Returns 1 if the signature is right, and 0 for everything else.
int32_t blood_license_verify(const uint8_t *public, size_t public_len, const uint8_t *message, size_t message_len,
                             const uint8_t *signature, size_t signature_len) {
    SecKeyRef k = load(public, public_len, kSecAttrKeyClassPublic);
    if (!k) return 0;
    CFDataRef m = data(message, message_len);
    CFDataRef s = data(signature, signature_len);
    CFErrorRef error = NULL;
    int32_t ok = m && s && SecKeyVerifySignature(k, SIGNING, m, s, &error) ? 1 : 0;
    drop(error);
    drop(s);
    drop(m);
    CFRelease(k);
    return ok;
}

int64_t blood_license_hash(const uint8_t *bytes, size_t len, uint8_t *out, size_t room) {
    if (room < CC_SHA256_DIGEST_LENGTH || len > UINT32_MAX) return -1;
    CC_SHA256(bytes, (CC_LONG)len, out);
    return CC_SHA256_DIGEST_LENGTH;
}

int64_t blood_license_seal(const uint8_t *public, size_t public_len, const uint8_t *plain, size_t plain_len,
                           uint8_t *out, size_t room) {
    SecKeyRef k = load(public, public_len, kSecAttrKeyClassPublic);
    if (!k) return -1;
    CFDataRef p = data(plain, plain_len);
    CFDataRef sealed = p ? SecKeyCreateEncryptedData(k, SEALING, p, NULL) : NULL;
    drop(p);
    CFRelease(k);
    return give(sealed, out, room);
}

int64_t blood_license_open(uint32_t enclave, const uint8_t *key, size_t key_len, const uint8_t *sealed,
                           size_t sealed_len, uint8_t *out, size_t room) {
    SecKeyRef k = load_private(enclave, key, key_len);
    if (!k) return -1;
    CFDataRef s = data(sealed, sealed_len);
    CFDataRef plain = s ? SecKeyCreateDecryptedData(k, SEALING, s, NULL) : NULL;
    drop(s);
    CFRelease(k);
    return give(plain, out, room);
}
