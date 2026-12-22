#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

# VITRAL: the checkout of VITRAL_HOME, built, and the link typescript/vitral
node scripts/vitral.mjs
npm install
npm run build
