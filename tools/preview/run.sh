#!/bin/sh
# Writes every page with sample data to build/preview. Then look at them:
#   python3 -m http.server -d build/preview 8123
set -eu
cd "$(dirname "$0")/../.."
rm -rf build/preview/assets
mkdir -p build/preview/assets
cp server/assets/* build/preview/assets/
blood run preview.main -- build/preview
