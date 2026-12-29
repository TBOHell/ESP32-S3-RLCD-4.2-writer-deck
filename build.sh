#!/bin/bash
set -eu
cd "$(dirname "$0")"
cli=arduino-cli
if [[ -x ./arduino-cli ]]; then cli=./arduino-cli; fi
"$cli" compile --jobs 6 -b esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=huge_app,PSRAM=opi --output-dir build Deck
