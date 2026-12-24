#!/bin/bash
# Removes Firing Order and what it saved (asks for your password).
set -uo pipefail
pkill -x FiringOrder 2>/dev/null || true
sudo rm -rf "/Applications/Firing Order.app"
for id in app launch; do sudo pkgutil --forget "com.au12.firingorder.$id" >/dev/null 2>&1 || true; done
rm -rf "$HOME/Library/WebKit/com.au12.firingorder" "$HOME/Library/Caches/com.au12.firingorder"
defaults delete com.au12.firingorder >/dev/null 2>&1 || true
echo "Firing Order removed"
