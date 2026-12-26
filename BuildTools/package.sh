#!/bin/bash
# Local Apple Silicon build. The application stays in this project's Work folder
# until its cooked map, source meshes, sound waves and controls pass the run.
set -eu
cd "$(dirname "$0")/.."
E="${UE_ENGINE_DIR:-/Users/Shared/Epic Games/UE_5.8/Engine}"
destination="$PWD/Work/Package"
if [[ "${1:-Development}" = "Shipping" ]]; then destination="$PWD/Work/Release"; fi
mkdir -p "$destination"
if [[ "${2:-}" != "reuse" ]]; then
    python3 -u BuildTools/localbuild.py "${1:-Development}"
fi
"$E/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/Bloom.uproject" \
    -target=Bloom -nop4 -platform=Mac -clientconfig="${1:-Development}" -architecture=arm64 \
    -skipbuild -cook -stage -pak -iostore -package -archive -archivedirectory="$destination" \
    -unattended -nocompileeditor -utf8output -nosign -map=/Engine/Maps/Entry </dev/null
