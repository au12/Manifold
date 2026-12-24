#!/bin/bash
# Removes Manifold and what it saved (asks for your password).
set -uo pipefail
pkill -x Manifold 2>/dev/null || true
sudo rm -rf "/Applications/Manifold.app"
for id in app launch; do sudo pkgutil --forget "com.au12.manifold.$id" >/dev/null 2>&1 || true; done
rm -rf "$HOME/Library/WebKit/com.au12.manifold" "$HOME/Library/Caches/com.au12.manifold"
defaults delete com.au12.manifold >/dev/null 2>&1 || true
echo "Manifold removed"
