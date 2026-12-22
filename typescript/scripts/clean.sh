#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

rm -rf output/*
rm -rf dist
rm -rf node_modules
rm -f vitral
rm -rf rpkBase/dist
rm -rf rpkBase/node_modules
rm -rf testsuite/ApplicationCases/RenderparkApplication/dist
rm -rf testsuite/ApplicationCases/RenderparkApplication/node_modules
rm -rf testsuite/MgfReaderTrace/dist
rm -rf testsuite/MgfReaderTrace/node_modules
rm -f package-lock.json
rm -f rpkBase/package-lock.json
rm -f testsuite/ApplicationCases/RenderparkApplication/package-lock.json
rm -f testsuite/MgfReaderTrace/package-lock.json
