#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
ffmpeg -loglevel error -nostdin -framerate 24 -start_number 0 -i Native/Clip/move%04d.png -frames:v 240 -c:v libx264 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart Evidence/A2_walk.mp4
ffprobe -v error -count_frames -select_streams v:0 -show_entries stream=width,height,r_frame_rate,nb_read_frames,duration -of default=nw=1 Evidence/A2_walk.mp4 > Evidence/video.txt
