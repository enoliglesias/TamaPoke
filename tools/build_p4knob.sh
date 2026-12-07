#!/usr/bin/env bash
# Build TamaPoke for the Waveshare ESP32-P4-Knob-Touch-AMOLED-1.75 (experimental).
#
# The board is an ESP32-P4, so it needs its own FQBN, plus -DBOARD_P4_KNOB_175.
# It uses a stock 32 MB partition scheme (13 MB app); sprites stay on the
# microSD card as on the original 1.75. Tested with ESP32 core 3.3.12, the
# version Waveshare's Arduino examples for this board require.
#
# Usage:
#   tools/build_p4knob.sh                      # -> ../out-p4knob (or $TAMAPOKE_OUT)
#   tools/build_p4knob.sh --out DIR
#   tools/build_p4knob.sh --flags '-DSOME_FLAG=1'   # extra compiler flags
#
# Flash (the CH343 USB-UART port, e.g. COM5 or /dev/ttyACM0):
#   arduino-cli upload -p PORT --fqbn "$FQBN" --input-dir OUT .
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${TAMAPOKE_OUT:-${ROOT}/../out-p4knob}"
EXTRA=""
FQBN="${FQBN_P4KNOB:-esp32:esp32:esp32p4:ChipVariant=postv3,FlashSize=32M,PartitionScheme=app13M_data7M_32MB,PSRAM=enabled}"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --out)   OUT="$2"; shift 2 ;;
    --flags) EXTRA="$2"; shift 2 ;;
    -h|--help) sed -n '2,15p' "$0"; exit 0 ;;
    *) echo "Unknown arg: $1" >&2; exit 1 ;;
  esac
done

mkdir -p "$OUT"
arduino-cli compile --warnings=all \
  --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DBOARD_P4_KNOB_175 ${EXTRA}" \
  --output-dir "$OUT" \
  "$ROOT"
echo "P4 Knob build OK -> $OUT"
