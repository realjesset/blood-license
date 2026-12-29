#!/bin/sh
# Installs the version of Blood that this repository is built with. `workspace.blood` names it.
set -eu
version=$(sed -n 's/.*toolchain: "\([0-9.]*\)".*/\1/p' "$(dirname "$0")/../workspace.blood")
[ -n "$version" ] || { echo "workspace.blood names no version of Blood." >&2; exit 1; }
installer=$(mktemp)
trap 'rm -f "$installer"' EXIT
curl -fsSL "https://raw.githubusercontent.com/anomalyco/blood/v$version/tools/install/install.sh" -o "$installer"
sh "$installer" --version "$version"
