#!/bin/sh
# Installs `blood-license`, the seller's tool. Nothing in your app needs it to run.
#
#   sh install.sh [--version X.Y.Z] [--bin DIR]
set -eu
version=0.3.0 # x-release-please-version
bin="$HOME/.local/bin"
while [ $# -gt 0 ]; do
    case "$1${2:+ value}" in
        "--version value") version="$2"; shift 2 ;;
        "--bin value") bin="$2"; shift 2 ;;
        *) echo "usage: install.sh [--version X.Y.Z] [--bin DIR]" >&2; exit 2 ;;
    esac
done
die() { echo "blood-license: $*" >&2; exit 1; }

[ "$(uname -s)-$(uname -m)" = Darwin-arm64 ] || die "this needs a Mac with Apple Silicon."
PATH="$HOME/.blood/bin:$PATH"
command -v blood >/dev/null || die "install Blood first: https://github.com/anomalyco/blood#get-started"
xcode-select -p >/dev/null 2>&1 || die "install Apple's command line tools first: xcode-select --install"

# It is built with the version of Blood that it was tested with. Blood downloads that one if it isn't
# here yet, beside the one you use.
export BLOOD_TOOLCHAIN_AUTO=1
unset BLOOD_TOOLCHAIN
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git -c advice.detachedHead=false clone --quiet --depth 1 --branch "v$version" https://github.com/realjesset/blood-license.git "$work/src" || die "there is no version $version."
(cd "$work/src" && blood pkg fetch >/dev/null) || die "its packages couldn't be fetched."
(cd "$work/src" && blood build issuer.main -o "$work/blood-license" >/dev/null) || die "it couldn't be built."
mkdir -p "$bin"
mv "$work/blood-license" "$bin/blood-license"
echo "Installed $bin/blood-license $version"
case ":$PATH:" in *":$bin:"*) ;; *) echo "Add it to your PATH: export PATH=\"$bin:\$PATH\"" ;; esac
