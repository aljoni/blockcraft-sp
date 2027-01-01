#!/bin/sh
# A continuous game take with its native audio. Display each captured LCD pair once.
set -eu
mkdir -p media
ffmpeg -v error -nostdin -y -threads 1 -filter_threads 1 \
    -f rawvideo -pixel_format rgb0 -s 240x160 -framerate 16777216/561792 -i build/script.raw \
    -f s16le -ar 32768 -ac 2 -i build/script.pcm \
    -vf 'scale=960:640:flags=neighbor,format=yuv420p' -c:v libx264 -crf 14 \
    -preset veryfast -threads 1 -af 'highpass=f=23,volume=2' -c:a aac -b:a 128k \
    -movflags +faststart media/OpenSP-Scripting.mp4
ffprobe -v error -show_entries stream=codec_name,width,height,duration,nb_frames \
    media/OpenSP-Scripting.mp4
