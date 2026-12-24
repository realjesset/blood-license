#!/bin/sh
# A customer's whole story, on a Mac: a server, an app that trusts it, and a license key.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
mkfifo "$work/hold"
KEEP="$work"; export KEEP
blood build server.main -o "$work/server" > /dev/null
tools/smoke.sh "$work/server" < "$work/hold" > "$work/smoke.log" 2>&1 &
smoke=$!
exec 3> "$work/hold"
cp online/example/trust.blood "$work/trust.before"
trap 'cp "$work/trust.before" online/example/trust.blood; exec 3>&-; wait $smoke 2>/dev/null || true; rm -rf "$work"' EXIT
fail() { echo "FAILED: $*" >&2; cat "$work/smoke.log" >&2; exit 1; }
for _ in $(seq 60); do [ -f "$work/ready" ] && break; sleep 0.25; done
[ -f "$work/ready" ] || fail "the server didn't get ready"

at=http://127.0.0.1:4197
key=$(sed 's/.*"key":"\([^"]*\)".*/\1/' "$work/license.json")
id=$(sed 's/.*"id":"\([^"]*\)".*/\1/' "$work/license.json")
seller() { curl -fs -H "Authorization: Bearer $(cat "$work/token")" "$@" > /dev/null; }
cp "$work/trust.blood" online/example/trust.blood
blood build online_example.main -o "$work/app" > /dev/null
app() { mac=$1; shift; EXAMPLE_DATA="$work/$mac" EXAMPLE_SERVER="${server:-$at}" "$work/app" "$@" 2>&1; }
says() { want=$1; shift; got=$("$@" || true); echo "$got" | grep -q "$want" || fail "expected '$want', got '$got'"; }

says "needs a license" app one
says "isn't right" app one activate AAAAA-BBBBB-CCCCC-DDDDD-EEEEE
says "Licensed to Smoke" app one activate "$(echo "$key" | tr 'A-Z-' 'a-z ')"
says "Licensed to Smoke" app one
says "already used on another Mac" app two activate "$key"
# Without the server it goes on working.
server=http://127.0.0.1:9 says "Licensed to Smoke" app one
server=http://127.0.0.1:9 says "can't be reached" app two activate "$key"
unset server
says "needs a license" app one deactivate
says "Licensed to Smoke" app two activate "$key"
seller -d '{}' "$at/v1/licenses/$id/suspend"
says "suspended" app two activate "$key"
says "Licensed to Smoke" app two
seller -d '{}' "$at/v1/licenses/$id/allow"
says "Licensed to Smoke" app two activate "$key"
# An app that doesn't accept the license gives its place back.
sed 's/REVOKED: \[str; 0\] = \[\]/REVOKED: [str; 1] = ["'"$id"'"]/' "$work/trust.blood" > online/example/trust.blood
grep -q "$id" online/example/trust.blood || fail "the test couldn't revoke the license"
blood build online_example.main -o "$work/refusing" > /dev/null
says "needs a license" app two deactivate
good=$work/app; mv "$work/app" "$work/kept"; cp "$work/refusing" "$good"
says "no longer accepted\|revoked" app one activate "$key"
mv "$work/kept" "$good"
says "Licensed to Smoke" app two activate "$key"
# Stopped after the answer, before the license was in place: the next start finishes it.
mv "$work/two/license-key" "$work/two/license-key.next"; rm "$work/two/license"
says "Licensed to Smoke" app two
[ -f "$work/two/license-key" ] && [ ! -f "$work/two/license-key.next" ] || fail "the activation wasn't finished"
# A server in trouble hasn't said no, so nothing is given up.
mv "$work/two/license-key" "$work/two/license-key.next"; rm "$work/two/license"
for status in 500 429; do
    python3 - 4199 $status <<'PY' &
import http.server, sys
class Broken(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        self.send_response(int(sys.argv[2])); self.end_headers()
        self.wfile.write(b'{"code": "server_error", "message": "x"}')
    def log_message(self, *a): pass
http.server.HTTPServer.allow_reuse_address = True
http.server.HTTPServer(("127.0.0.1", int(sys.argv[1])), Broken).serve_forever()
PY
    broken=$!
    sleep 1
    server=http://127.0.0.1:4199 says "can't be reached" app two
    kill $broken; wait $broken 2>/dev/null || true
done
unset server
[ -f "$work/two/license-key.next" ] || fail "a server error lost the key"
says "Licensed to Smoke" app two
# This Mac's key is no use any more: the app still starts and says so.
cp "$work/two/mac.json" "$work/mac.before"; echo "{" > "$work/two/mac.json"
says "key can" app two
cp "$work/mac.before" "$work/two/mac.json"
says "Licensed to Smoke" app two
# The same while the license was already in place: only the key is put right, without the server.
mv "$work/two/license-key" "$work/two/license-key.next"
server=http://127.0.0.1:9 says "Licensed to Smoke" app two
[ -f "$work/two/license-key" ] || fail "the key of the installed license was lost"
# A key of another license is left from before one was entered by hand. It isn't used any more.
cp "$work/two/license-key" "$work/key.before"; printf 'another 1\nAAAAA-BBBBB' > "$work/two/license-key"
says "wasn't activated" app two deactivate
says "Licensed to Smoke" app two
# Nor is one of an activation that was stopped before that, and its place is given back.
mv "$work/key.before" "$work/two/license-key.next"; sed -i '' '1s/.*/another 1/' "$work/two/license-key.next"
# Until the server knows, the key is kept.
server=http://127.0.0.1:9 says "Licensed to Smoke" app two
unset server
[ -f "$work/two/license-key.next" ] || fail "a place was forgotten without giving it back"
says "Licensed to Smoke" app two
[ ! -f "$work/two/license-key.next" ] && [ ! -f "$work/two/license-key" ] || fail "an old key is still there"
# A key that was copied over two lines stays whole.
split=$(printf '%s\n%s' "$(echo "$key" | cut -c1-12)" "$(echo "$key" | cut -c13-)")
says "Licensed to Smoke" app two activate "$split"
says "needs a license" app two deactivate
says "Licensed to Smoke" app two activate "$key"
# Another key on the same Mac frees the place of the first one.
other=$(curl -fs -H "Authorization: Bearer $(cat "$work/token")" -d '{"product":"example","name":"Second"}' "$at/v1/licenses" | sed 's/.*"key":"\([^"]*\)".*/\1/')
says "Licensed to Second" app two activate "$other"
says "Licensed to Smoke" app one activate "$key"
says "needs a license" app one deactivate
# Also if the app was stopped before it could, or the server didn't hear it.
says "Licensed to Smoke" app two activate "$key"
cp "$work/two/license-key" "$work/first"
says "Licensed to Second" app two activate "$other"
mv "$work/two/license-key" "$work/two/license-key.next"; mv "$work/first" "$work/two/license-key"
says "Licensed to Smoke" app one activate "$key"
says "needs a license" app one deactivate
curl -fs -d "{\"product\":\"example\",\"key\":\"$key\",\"mac\":\"$(EXAMPLE_DATA="$work/two" "$work/app" --mac)\"}" "$at/v1/activate" > /dev/null
server=http://127.0.0.1:9 says "Licensed to Second" app two
unset server
[ -f "$work/two/license-key.old" ] || fail "the first key was forgotten before its place was free"
says "already used" app one activate "$key"
# Another change in the meantime doesn't lose it.
third=$(curl -fs -H "Authorization: Bearer $(cat "$work/token")" -d '{"product":"example","name":"Third"}' "$at/v1/licenses" | sed 's/.*"key":"\([^"]*\)".*/\1/')
says "Licensed to Third" app two activate "$third"
[ ! -f "$work/two/license-key.old" ] || fail "not every place was given back"
says "Licensed to Smoke" app one activate "$key"
says "needs a license" app one deactivate
says "Licensed to Second" app one activate "$other"
says "needs a license" app one deactivate
says "Licensed to Smoke" app two activate "$key"
says "Licensed to Second" app two activate "$other"
printf '%s' "$(echo "$third" | tr -d -)" > "$work/two/license-key.old"
# It asks once an hour, so that a Mac without the internet isn't slowed down.
rm -f "$work/two/check-in-asked"
says "Licensed to Second" app two
[ ! -f "$work/two/license-key.old" ] || fail "the first key is still there"
says "Licensed to Smoke" app one activate "$key"
says "needs a license" app one deactivate
says "Licensed to Smoke" app two activate "$key"
# A key file that can't be read isn't taken for a missing one.
chmod 000 "$work/two/license-key"
says "license-key" app two activate "$other"
chmod 600 "$work/two/license-key"
grep -q "$(echo "$key" | cut -c1-5)" "$work/two/license-key" || fail "an unreadable key was replaced"
says "Licensed to" app two
says "Licensed to Smoke" app two activate "$key"
[ -z "$(find "$work/one" "$work/two" -name 'request*')" ] || fail "a request was left behind"
[ "$(stat -f %Lp "$work/two/license-key")" = 600 ] || fail "others can read the license key"
echo "e2e: ok"
