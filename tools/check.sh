#!/bin/sh
# Everything that should pass before a commit.
set -eu
cd "$(dirname "$0")/.."
tools/assets.sh --check
blood check license issuer online online/example example server server/ui tools/preview
blood lint license/*.blood issuer/*.blood online/*.blood online/example/*.blood example/*.blood server/*.blood server/ui/*.blood tools/preview/*.blood
blood test
