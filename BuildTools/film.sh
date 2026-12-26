#!/bin/bash
# Rehearsal with viewport key events. Record the game alone, never the desktop.
set -eu
cd "$(dirname "$0")/.."
name="${1:-Rehearsal}"; fps="${2:-30}"; seconds="${3:-70}"; pass="${4:-0}"
[[ "$name" =~ ^[a-zA-Z][a-zA-Z0-9_-]*$ ]]
out="$PWD/Work/$name"; mkdir -p "$out"
W=${BLOOM_W:-1920}; H=${BLOOM_H:-1080}
((W>0 && H>0 && W%2==0 && H%2==0)) || { echo "Use even dimensions for H.264 export"; exit 1; }
export BLOOM_W=$W BLOOM_H=$H
pipe="$PWD/Work/Bloom.pipe"
mkfifo "$pipe" || { echo "Finish the other recording first."; exit 1; }
cleanup() {
    if test -n "${fp:-}" && kill -0 "$fp" 2>/dev/null; then kill "$fp" 2>/dev/null || true; fi
    if [[ -p "$pipe" ]]; then unlink "$pipe"; fi
}
trap cleanup EXIT
BuildTools/encode.sh "$pipe" "$out" "$fps" >"$out/ffmpeg.log" 2>&1 &
fp=$!
shift_scene=()
case "$pass" in 25) shift_scene=(-BloomMark=17.898);; 17) shift_scene=(-BloomWood -BloomMark=11.529);; 11|12|13|16|19) shift_scene=(-BloomWood -BloomMark=11.21);; esac
BuildTools/engine.sh play ${shift_scene[@]+"${shift_scene[@]}"} -BloomPilot -BloomCapture -BloomHz="$fps" -BloomDuration="$seconds" -BloomPass="$pass" -stdout -FullStdOutLogOutput -unattended -NoSound -NoVSync -ForceRes -RenderOffscreen >"$out/take.log" 2>&1 || { tail -20 "$out/take.log"; exit 1; }
grep -q "Frame 0 at ${W}x${H}" "$out/take.log" || { grep 'Bloom |' "$out/take.log" | tail -5; exit 1; }
wait "$fp"; unset fp
if grep -E 'Failed to compile Material|LogTemp: Error:|: fatal error:' "$out/take.log"; then exit 1; fi
cp Work/Route.csv Work/Faders.csv Work/Cues.csv Work/Wings.csv "$out"
grep 'Bloom |' "$out/take.log" | tail -12
ls -lh "$out/silent.mp4"
