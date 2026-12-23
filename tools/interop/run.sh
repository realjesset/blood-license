#!/bin/sh
# Needs a Mac with OpenSSL 3 or newer. Set OPENSSL to where it is installed.
set -eu
cd "$(dirname "$0")/../.."
ssl="${OPENSSL:-$(brew --prefix openssl)}"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
flags="-Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined"
for f in security openssl; do
    prefix=$([ $f = security ] && echo apple_ || echo ossl_)
    sed "s/blood_license_/$prefix/g" "license/$f.c" > "$out/$f.c"
    # shellcheck disable=SC2086
    clang $flags -I"$ssl/include" -c "$out/$f.c" -o "$out/$f.o"
done
# shellcheck disable=SC2086
clang $flags tools/interop/interop.c "$out/security.o" "$out/openssl.o" -L"$ssl/lib" -lcrypto \
    -framework Security -framework CoreFoundation -o "$out/interop"
"$out/interop"
