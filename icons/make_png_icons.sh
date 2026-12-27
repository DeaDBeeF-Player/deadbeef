#!/bin/sh
# Draws the PNG icons from the SVG sources; run it after a change of one of them. Needs rsvg-convert (librsvg).
#
#   scalable/deadbeef.svg   from 36 pixels on
#   deadbeef-small.svg      16 to 32 pixels
#
# The PNGs of the asset catalog of the macOS UI are for systems which can't show plugins/cocoaui/AppIcon.icon. They have
# the margin that macOS icons have: the tile takes 824 of 1024 pixels. AppIcon.icon has its own layers: change them too.
set -e
cd "$(dirname "$0")"

for size in 16 22 24 32; do
    mkdir -p "${size}x${size}"
    rsvg-convert -w $size -h $size deadbeef-small.svg -o "${size}x${size}/deadbeef.png"
done
for size in 36 48 64 72 96 128 192 256 512 1024; do
    mkdir -p "${size}x${size}"
    rsvg-convert -w $size -h $size scalable/deadbeef.svg -o "${size}x${size}/deadbeef.png"
done

# mac_icon SIZE SOURCE WIDTH FILE...: WIDTH is how many units of the 512 of the source the tile has
mac_icon() {
    size=$1
    source=$2
    width=$3
    shift 3
    drawn=$(awk "BEGIN { print $size * 824 / 1024 * 512 / $width }")
    offset=$(awk "BEGIN { print ($size - $drawn) / 2 }")
    for file in "$@"; do
        rsvg-convert -w "$drawn" -h "$drawn" --page-width $size --page-height $size --left "$offset" --top "$offset" \
            "$source" -o "../plugins/cocoaui/Images.xcassets/AppIcon.appiconset/$file"
    done
}
mac_icon 16 deadbeef-small.svg 512 deadbeef-9.png
mac_icon 32 deadbeef-small.svg 512 deadbeef-2.png deadbeef-6.png
mac_icon 64 scalable/deadbeef.svg 480 deadbeef-7.png
mac_icon 128 scalable/deadbeef.svg 480 deadbeef-4.png
mac_icon 256 scalable/deadbeef.svg 480 deadbeef-3.png deadbeef-5.png
mac_icon 512 scalable/deadbeef.svg 480 deadbeef-1.png deadbeef-8.png
mac_icon 1024 scalable/deadbeef.svg 480 deadbeef.png
