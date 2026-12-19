#!/bin/sh
set -e
cd "$(dirname "$0")"
magick -size 32x32 xc:none -fill white -draw 'roundrectangle 0,0 31,31 12,12' rounded-6.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 2 -draw 'roundrectangle 1,1 30,30 11,11' outline-6.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 4 -draw 'roundrectangle 2,2 29,29 10,10' ring-6.png
magick -size 40x40 xc:none -fill white -draw 'roundrectangle 0,0 39,39 16,16' rounded-8.png
magick -size 40x40 xc:none -fill none -stroke white -strokewidth 2 -draw 'roundrectangle 1,1 38,38 15,15' outline-8.png
magick -size 16x16 xc:none -fill white -draw 'circle 7.5,7.5 7.5,0' pill.png
magick -size 24x24 xc:none -fill white -draw 'roundrectangle 0,0 23,23 8,8' rounded-4.png
magick -size 24x24 xc:none -fill none -stroke white -strokewidth 2 -draw 'roundrectangle 1,1 22,22 7,7' outline-4.png
magick -size 36x36 xc:none -fill white -draw 'circle 17.5,17.5 17.5,0' circle.png
magick -size 36x36 xc:none -fill none -stroke white -strokewidth 2 -draw 'circle 17.5,17.5 17.5,1' circle-outline.png
magick -size 36x36 xc:none -fill none -stroke white -strokewidth 4 -draw 'stroke-linecap round stroke-linejoin round polyline 9.5,18.5 15.5,24.5 26.5,12.5' check.png
magick -size 56x56 xc:none -fill white -draw 'circle 27.5,29.5 27.5,10' -blur 0x3 knob-shadow.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 3.5 -draw 'stroke-linecap round stroke-linejoin round polyline 13,8.5 20.5,16 13,23.5' arrow-r.png
magick arrow-r.png -flop arrow-l.png
magick arrow-r.png -rotate 90 arrow-d.png
magick arrow-r.png -rotate -90 arrow-u.png
magick -size 80x80 xc:none -fill white -draw 'roundrectangle 16,16 63,63 16,16' -blur 0x6 shadow-8.png
magick -size 80x44 xc:none -fill white -draw 'roundrectangle 0,0 79,43 22,22' switch-track.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 3 -draw 'stroke-linecap round line 10.5,10.5 21.5,21.5 line 21.5,10.5 10.5,21.5' win-close.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 3 -draw 'roundrectangle 10,10 22,22 3,3' win-max.png
magick -size 32x32 xc:none -fill none -stroke white -strokewidth 3 -draw 'stroke-linecap round line 10.5,21.5 21.5,21.5' win-min.png
magick -size 64x64 xc:none -fill none -stroke white -strokewidth 7 -draw 'circle 32,32 32,5' spin-track.png
for i in $(seq 0 23); do
  a=$((i * 15 - 90))
  magick -size 64x64 xc:none -fill none -stroke white -strokewidth 7 -draw "stroke-linecap round ellipse 32,32 27,27 $a,$((a + 110))" spin-arc-$(printf %02d $i).png
done
