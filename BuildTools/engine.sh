#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
E="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.8/Engine}"
A="$E/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
P="$PWD/Bloom.uproject"
mkdir -p Work
Task="${1:-build}"
shift || true
case "$Task" in
build) "$E/Build/BatchFiles/Mac/Build.sh" BloomEditor Mac Development -Project="$P" -WaitMutex -NoHotReloadFromIDE -architecture=arm64 "$@" ;;
play) exec "$A" "$P" -game -NoSplash -NoAnalytics -windowed -ResX="${BLOOM_W:-1920}" -ResY="${BLOOM_H:-1080}" -NoScreenMessages "$@" ;;
py) exec "$A" "$P" -run=pythonscript -script="$PWD/BuildTools/$1.py" -unattended -nop4 -NoSplash -NoSound -NoAnalytics -NullRHI -stdout -FullStdOutLogOutput ;;
esac
