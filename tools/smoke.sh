#!/bin/sh
# Starts a server that was built, and uses it as a person and as a script would.
set -eu
server=$(realpath "$1")
port=4197
export BLOOD_LICENSE_LISTEN="127.0.0.1:$port"
work=$(mktemp -d)
export BLOOD_LICENSE_DATA="$work/data"
"$server" serve 2> "$work/log" &
pid=$!
trap 'kill $pid 2>/dev/null || true; rm -rf "$work"' EXIT
at="http://127.0.0.1:$port"
for _ in $(seq 40); do curl -fs "$at/health" > /dev/null && break; sleep 0.25; done
fail() { echo "FAILED: $*" >&2; cat "$work/log" >&2; exit 1; }
grep -q 'no password' "$work/log" || fail "it didn't say that a password is needed"
password=$("$server" password 2>&1 | sed -n 's/.*password is //p')
! grep -q "$password" "$work/log" || fail "the password is in the log"
if BLOOD_LICENSE_LISTEN=127.0.0.1:4198 "$server" serve 2> "$work/second"; then fail "two servers share a database"; fi
grep -q "already running" "$work/second" || fail "a second server gave another reason: $(cat "$work/second")"
jar="$work/jar"
page() { curl -fs -b "$jar" -c "$jar" "$at$1"; }
post() { path=$1; shift; curl -s -o "$work/out" -w '%{http_code}' -b "$jar" -c "$jar" --data-urlencode "form_token=$token" "$@" "$at$path"; }

token=x
[ "$(post /login --data-urlencode "password=wrong")" = 403 ] || fail "a wrong password got in"
[ "$(post /login --data-urlencode "password=$password")" = 303 ] || fail "the password didn't work"
token=$(page /products/new | sed -n 's/.*name="form_token" value="\([^"]*\)".*/\1/p' | head -1)
[ -n "$token" ] || fail "no form token on the page"
[ "$(post /products --data-urlencode "name=Example")" = 303 ] || fail "no product"
[ "$(post /tokens --data-urlencode "name=smoke")" = 200 ] || fail "no token"
api=$(grep -o 'blt_[A-Z0-9]*' "$work/out" | head -1)
made=$(curl -fs -H "Authorization: Bearer $api" -d '{"product":"example","name":"Smoke"}' "$at/v1/licenses") || fail "the API made no license"
echo "$made" | grep -q '"key":"' || fail "no key in $made"
if [ -n "${KEEP:-}" ]; then
    # For tools/e2e.sh: what it needs to go on, until it closes our input.
    page "/products/example/trust.blood?namespace=online_example" > "$KEEP/trust.blood"
    echo "$made" > "$KEEP/license.json"
    echo "$api" > "$KEEP/token"
    echo ready > "$KEEP/ready"
    cat > /dev/null
fi
kill $pid
wait $pid || fail "it didn't stop cleanly"
echo "smoke: ok"
