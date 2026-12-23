#!/bin/sh
# Everything that should pass before a commit.
set -eu
cd "$(dirname "$0")/.."
blood check license issuer example
blood lint license/*.blood issuer/*.blood example/*.blood
blood test
