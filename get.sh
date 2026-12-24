#!/bin/bash
# Installs Firing Order on a Mac: downloads the newest installer and opens it.
#   curl -fsSL https://raw.githubusercontent.com/au12/firing-order/main/get.sh | bash
set -euo pipefail
[ "$(uname)" = Darwin ] || { echo "This is the Mac installer. For Windows and Unraid see https://github.com/au12/firing-order"; exit 1; }
DEST="$HOME/Downloads/FiringOrder.pkg"
echo "Downloading the newest Firing Order to Downloads"
curl -fL --progress-bar -o "$DEST" "https://github.com/au12/firing-order/releases/latest/download/FiringOrder.pkg"
open "$DEST"
