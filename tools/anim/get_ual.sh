#!/bin/bash
# Fetches Quaternius' Universal Animation Library (standard version, CC0 1.0) for tools/anim/fcf_anim.py: the glTF
# copy kept at github.com/J-Ponzo/gltf-universal-animation-library, at the commit the clips in src/anim_clips.h were
# made from, into a NEW directory (it must not exist: somebody else's files get a place of their own).
#   bash tools/anim/get_ual.sh /tmp/ual        then:
#   python3 -I tools/anim/fcf_anim.py /tmp/ual/glTF/AnimationLibrary_Godot_Standard.gltf -o src/anim_clips.h --check-cpp
# The library itself is not kept in this repository (4 MB; the author's page: quaternius.com/packs/universalanimationlibrary.html).
set -eu
DEST="${1:?usage: get_ual.sh <new directory>}"
COMMIT=e24c23cf2a1323488a3faa226ea7ea21f644b73e
[ -e "$DEST" ] && { echo "$DEST exists already: give a new directory"; exit 1; }
git init -q "$DEST"
git -C "$DEST" fetch -q --depth 1 https://github.com/J-Ponzo/gltf-universal-animation-library "$COMMIT"
git -C "$DEST" -c advice.detachedHead=false checkout -q FETCH_HEAD
cd "$DEST"
sha256sum -c - <<'SUMS'
0ff075c7ad6855c5c2c37a171592ee8f0d6ab2f58259e2be77a9b63dd8027765  glTF/AnimationLibrary_Godot_Standard.gltf
6e65377d81558333c4093dbb144a48fd19019343d82b1a3a7992a98ec0e0543c  glTF/AnimationLibrary_Godot_Standard.bin
SUMS
echo "the library is in $DEST/glTF (CC0 1.0: $DEST/LICENSE)"
