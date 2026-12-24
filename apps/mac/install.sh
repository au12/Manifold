#!/bin/bash
# From a copy of the source: builds the app, packs the installer and opens it.
set -euo pipefail
cd "$(dirname "$0")"
(cd ../.. && node tools/build-web.mjs)
./build.sh
scripts/make_pkg.sh
open dist/FiringOrder.pkg
