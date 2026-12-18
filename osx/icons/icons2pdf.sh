#!/usr/bin/env bash
# icons2pdf.sh: convert every SVG icon in osx/icons/svg to a PDF of the same name in osx/icons/pdf.
#
# Usage:
#   osx/icons/icons2pdf.sh [NAME...]
#
#   NAME...   icon base names (with or without .svg), e.g. btnplayTemplate. Without NAME all icons are converted.
#
# Needs rsvg-convert (librsvg): `brew install librsvg` on macOS, `apt install librsvg2-bin` on Linux.
#
# The output is PDF 1.4 (--format=pdf1.4) on purpose: newer versions use object streams and cross-reference streams,
# which the PDF reader of ApeKitten (external/ApeKitten/ApeKitten/PDF/) does not read.
#
# The PDF page size is the SVG width/height with 1 user unit = 1 point (72 dpi), so an SVG with
# width="12" height="10" gives a 12x10 pt MediaBox, the same as the original icon PDFs.

set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
svg_dir="$here/svg"
pdf_dir="$here/pdf"

if ! command -v rsvg-convert >/dev/null 2>&1; then
    echo "error: rsvg-convert not found (brew install librsvg / apt install librsvg2-bin)" >&2
    exit 1
fi

mkdir -p "$pdf_dir"

files=()
if [ $# -gt 0 ]; then
    for name in "$@"; do
        name="${name%.svg}"
        files+=("$svg_dir/$name.svg")
    done
else
    for f in "$svg_dir"/*.svg; do
        [ -e "$f" ] && files+=("$f")
    done
fi

if [ ${#files[@]} -eq 0 ]; then
    echo "error: no SVG files in $svg_dir" >&2
    exit 1
fi

failed=0
for svg in "${files[@]}"; do
    if [ ! -f "$svg" ]; then
        echo "missing: $svg" >&2
        failed=1
        continue
    fi
    base="$(basename "$svg" .svg)"
    if rsvg-convert --format=pdf1.4 --dpi-x=72 --dpi-y=72 --output="$pdf_dir/$base.pdf" "$svg"; then
        echo "$base.svg -> pdf/$base.pdf"
    else
        echo "failed: $svg" >&2
        failed=1
    fi
done

exit $failed
