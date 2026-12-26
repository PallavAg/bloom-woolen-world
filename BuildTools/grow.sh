#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export PYTHONPATH="$PWD/Art"
blender -b --factory-startup --python-exit-code 1 --python-expr "import os,sys; sys.path.insert(0, os.environ['PYTHONPATH'])" --python "$PWD/Art/$1.py" -- "${@:2}"
