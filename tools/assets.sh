#!/bin/sh
# Puts the files in server/assets into server/assets.blood, because Blood can't embed files yet.
# With --check it only says whether that file is up to date.
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp)
trap 'rm -f "$out"' EXIT
{
    echo "/// Made from the files in \`assets/\` by \`tools/assets.sh\`. Don't edit it by hand."
    echo "namespace server"
    for pair in APP_CSS:app.css APP_JS:app.js ICON_SVG:icon.svg; do
        file="server/assets/${pair#*:}"
        if grep -q '"####' "$file"; then echo "$file can't contain \"####" >&2; exit 1; fi
        printf '\nconst %s: str = r####"' "${pair%%:*}"
        cat "$file"
        printf '"####\n'
    done
} > "$out"
if [ "${1:-}" = --check ]; then
    cmp -s "$out" server/assets.blood || { echo "Run tools/assets.sh: server/assets.blood is out of date." >&2; exit 1; }
else
    cp "$out" server/assets.blood
fi
