#!/bin/bash
# Installs Manifold on a Mac: downloads the newest installer and opens it.
#   curl -fsSL https://raw.githubusercontent.com/au12/Manifold/main/get.sh | bash
set -euo pipefail
[ "$(uname)" = Darwin ] || { echo "This is the Mac installer. For Windows and Unraid see https://github.com/au12/Manifold"; exit 1; }
DEST="$HOME/Downloads/Manifold.pkg"
echo "Downloading the newest Manifold to Downloads"
curl -fL --progress-bar -o "$DEST" "https://github.com/au12/Manifold/releases/latest/download/Manifold.pkg"
open "$DEST"
