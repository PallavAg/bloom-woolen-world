#!/bin/bash
# Recreate the authored set from source. Work entirely inside the Bloom project.
# Run with a closed Bloom editor. Hand edits to generated art must be saved
# separately or ported to the sculpting scripts before invoking this command.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Art/Sound Content/Loom Content/Splash Captures Work/Lantern
mode="$*"
grow() { BuildTools/grow.sh "$@"; }
compile_helpers() {
    for tool in soak nap last trim card; do
        c++ -O3 -ffast-math -std=c++20 -mcpu=native "BuildTools/$tool.cpp" -o "Work/$tool"
    done
}
valley() {
    for sheet in folds crossing horizon mill meadow; do grow "$sheet"; done
    python3 BuildTools/bundle.py Valley Folds Bridge River Ridges Mill Meadow
    Work/soak Valley 160
    Work/trim Content/Loom/Valley.loom Work/Visible.loom
    mv Work/Visible.loom Content/Loom/Valley.loom
    grow thistledown
    cp Work/Thistledown.raw Content/Loom/Thistledown.loom
    grow track
    Work/last
    grow florist
    Work/soak Petals 128
    grow motes
    grow wings
    Work/soak Visitors 112
    grow brook
    cp Work/Brook.raw Content/Loom/Brook.loom
    cp Work/Breezes.raw Content/Loom/Breezes.loom
    python3 BuildTools/keycaps.py
}
traveler() {
    grow pip
    grow atelier
    Work/soak Pip 176
}
lantern_wood() {
    grow grove
    Work/soak Grove 104
    grow luna
    Work/soak Luna 96
    for piece in Kindles Acorn Wishes Skippers Buttonhole Crowns; do
        name="$(printf '%s' "$piece" | tr '[:upper:]' '[:lower:]')"
        grow "$name"
        cp "Work/$piece.raw" "Content/Loom/$piece.loom"
    done
}
night_masters() {
    for item in wood luna portal; do grow nightstudio "--$item"; done
}
editable() {
    night_masters
    grow workshop --flowers
    grow workshop
}
fibres() {
    python3 BuildTools/nap.py
    python3 BuildTools/pile.py
    Work/card
    BLOOM_REFRESH_TEXTURES=1 BuildTools/engine.sh py materials >Work/Materials.log 2>&1
    grep 'BLOOM materials complete' Work/Materials.log
}
soundscape() {
    python3 BuildTools/score.py
    python3 BuildTools/nightscore.py
    python3 BuildTools/brookscore.py
    python3 BuildTools/overture.py
    BuildTools/engine.sh py score_assets >Work/SoundImport.log 2>&1
}
prologue() {
    grow prelude
    Work/soak Prelude 44
    python3 BuildTools/keycaps.py
}
identity() {
    grow tag
    python3 BuildTools/icon.py
    grow title
}
case "$mode" in
    geometry) compile_helpers; traveler; valley; lantern_wood; prologue ;;
    character) compile_helpers; traveler ;;
    scene) compile_helpers; valley; grow workshop --flowers; grow workshop ;;
    night) compile_helpers; lantern_wood; night_masters ;;
    masters) editable ;;
    sound) soundscape ;;
    fibres) compile_helpers; fibres ;;
    identity) identity ;;
    prologue) compile_helpers; prologue ;;
    all)
        BuildTools/engine.sh build
        compile_helpers
        traveler
        valley
        lantern_wood
        prologue
        fibres
        soundscape
        python3 BuildTools/checkmill.py
        echo "Ready to play with BuildTools/engine.sh play"
        ;;
    *) echo "Choose all, geometry, character, scene, night, masters, fibres, sound, identity or prologue." >&2; exit 2 ;;
esac
