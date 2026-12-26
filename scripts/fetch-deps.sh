#!/usr/bin/env bash
# Downloads the pinned C++ dependencies into third_party/ and verifies their SHA-256.
# OpenCV comes from the system package manager: sudo apt-get install libopencv-dev
# Safe to re-run: anything already in place is skipped.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
tp="$root/third_party"
mkdir -p "$tp/dl"

name="onnxruntime-linux-x64-1.20.1.tgz"
url="https://github.com/microsoft/onnxruntime/releases/download/v1.20.1/$name"
sha256="67db4dc1561f1e3fd42e619575c82c601ef89849afc7ea85a003abbac1a1a105"

if [ -f "$tp/onnxruntime-linux-x64-1.20.1/lib/libonnxruntime.so" ]; then
    echo "ok        $name"
else
    [ -f "$tp/dl/$name" ] || { echo "download  $name"; curl -fsSL -o "$tp/dl/$name" "$url"; }
    echo "$sha256  $tp/dl/$name" | sha256sum --check --quiet || { rm -f "$tp/dl/$name"; exit 1; }
    echo "extract   $name"
    tar -xzf "$tp/dl/$name" -C "$tp"
fi
echo "dependencies ready in $tp"
