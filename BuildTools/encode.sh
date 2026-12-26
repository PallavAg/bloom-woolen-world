#!/bin/bash
# Read raw Unreal viewport pixels once. Optional photographs keep their full
# RGB values before the video branch converts to broadcast-range BT.709.
set -euo pipefail
pipe=$1;out=$2;fps=$3
W=$BLOOM_W; H=$BLOOM_H
convert='scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709'
filters=(-vf "$convert")
photos=()
if [[ -n "${BLOOM_STILL_TIMES:-}" ]]; then
    mkdir -p "$out/Stills"
    expr=$(python3 - "$fps" "$BLOOM_STILL_TIMES" <<'PY'
import sys,math
fps=int(sys.argv[1])
times=sorted(set(math.floor(float(x)*fps+.5) for x in sys.argv[2].split(',')))
assert times and min(times)>=0 and max(times)<1_000_000
print('+'.join('eq(n,%d)'%n for n in times))
PY
    )
    filters=(-filter_complex "[0:v]split=2[reel][album];[reel]$convert[film];[album]select='$expr',format=rgb24[still]" -map '[film]')
    photos=(-map '[still]' -c:v png -compression_level 4 -threads 3 -fps_mode passthrough -frame_pts 1 -f image2 "$out/Stills/%06d.png")
fi
exec ffmpeg -nostdin -hide_banner -loglevel warning -y -f rawvideo -pix_fmt bgra -video_size "${W}x${H}" -framerate "$fps" -i "$pipe" \
    "${filters[@]}" -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -x264-params colorprim=bt709:transfer=bt709:colormatrix=bt709 -threads 10 -preset "${BLOOM_PRESET:-veryfast}" -crf "${BLOOM_CRF:-16}" -movflags +faststart "$out/silent.mp4" \
    ${photos[@]+"${photos[@]}"}
