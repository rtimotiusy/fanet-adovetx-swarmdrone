#!/bin/bash
# Jalankan 15 label skenario (1.500 simulasi) dan buat ALL_SUMMARY.csv.
set -e
CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."

export REQUIRE_CONTROL=1  # Hentikan pengolahan jika ada XML tanpa log kontrol.

# Folder hasil mengikuti FOLDER_HASIL di jalankan_skenario.sh.
FOLDER_HASIL=$(sed -n 's/^FOLDER_HASIL="\(.*\)"$/\1/p' program/jalankan_skenario.sh)
if [ -z "$FOLDER_HASIL" ]; then
  echo "[GAGAL] FOLDER_HASIL tidak ditemukan di program/jalankan_skenario.sh."
  exit 1
fi

echo "=========================================================="
echo "  SEMUA 15 SKENARIO (STRICT REQUIRE_CONTROL=1)"
echo "=========================================================="

# Urutan argumen tiap skenario: jumlah node, kecepatan, beban, label.
SCENARIOS=(
  "5  10 16  T13K1"
  "10 10 16  T13K2"
  "15 10 16  T13K3"
  "20 10 16  T13K4"
  "10 5  16  T14K1"
  "10 10 16  T14K2"
  "10 15 16  T14K3"
  "10 20 16  T14K4"
  "10 10 16  T15K1"
  "10 10 64  T15K2"
  "10 10 128 T15K3"
  "5  5  16  T16K1"
  "5  20 16  T16K2"
  "20 5  16  T16K3"
  "20 20 16  T16K4"
)

TOTAL=${#SCENARIOS[@]}
COUNT=0

for SCEN in "${SCENARIOS[@]}"; do
  COUNT=$((COUNT + 1))
  echo ""
  echo ">>> [$COUNT/$TOTAL] Skenario: $SCEN"
  ./program/jalankan_skenario.sh $SCEN
  echo ">>> [$COUNT/$TOTAL] SELESAI"
done

echo ""
echo "=========================================================="
echo "  SEMUA 15 SKENARIO SELESAI"
echo "=========================================================="

echo ""
echo "File ringkasan akhir:"
ls -la "$FOLDER_HASIL"/ALL_SUMMARY.csv 2>/dev/null
echo "=========================================================="
