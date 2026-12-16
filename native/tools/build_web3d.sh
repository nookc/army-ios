#!/bin/bash
# v8h-88: dong goi The gioi 3D (Three.js) -> native/web3d/dist (index.html + the_gioi.js). Can node + esbuild + three@0.170.0 + xbr-js@2.0.1 (npm).
#   NODE_DIR=<thu muc co node_modules/three va esbuild> bash native/tools/build_web3d.sh
set -e
N=$(cd "$(dirname "$0")/.." && pwd)
ND=${NODE_DIR:-$N/web3d}
mkdir -p "$N/web3d/dist"
NODE_PATH="$ND/node_modules" "$ND/node_modules/.bin/esbuild" "$N/web3d/src/main.js" --bundle --format=iife --minify --target=es2019 \
  --legal-comments=none --outfile="$N/web3d/dist/the_gioi.js" --log-level=warning
cp "$N/web3d/src/index.html" "$N/web3d/dist/index.html"
ls -la "$N/web3d/dist"
