#!/bin/bash
# Jalankan satu skenario dengan 50 run per protokol, lalu buat ringkasan CSV.
#
# Jalankan dari direktori ns-3:
#   ./program/jalankan_skenario.sh <nUav> <speed> <offeredLoad> <label>
#   ./program/jalankan_skenario.sh 5 10 16 T13K1
#
# Folder hasil diatur lewat FOLDER_HASIL.
# PARSE_ONLY=1 memakai hasil simulasi yang sudah ada.
# REQUIRE_CONTROL=1 mewajibkan log kontrol untuk setiap XML.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

GARIS="=============================================================="

# Ikuti nama berkas dari MakeResultPrefix(), termasuk format angka 10 untuk 10.0.
prefiks_run() {
    local proto_tag=$1
    local run=$2
    echo "${FOLDER_HASIL}/${LABEL}-n$(printf %g "$N_UAV")-v$(printf %g "$SPEED")-load$(printf %g "$OFFERED_LOAD")-${proto_tag}-run${run}"
}

# Periksa kelima berkas dan waktu modifikasinya jika ada penanda waktu.
cek_keluaran() {
    local prefix=$1
    local penanda=${2:-}
    local suf
    for suf in .xml -control.csv -positions.csv -rerr.csv -routelifetime.csv; do
        if [ ! -f "${prefix}${suf}" ]; then
            echo "[GAGAL] Keluaran tidak ada: ${prefix}${suf}"
            exit 1
        fi
        if [ -n "$penanda" ] && [ ! "${prefix}${suf}" -nt "$penanda" ]; then
            echo "[GAGAL] Keluaran bukan hasil pemanggilan ini: ${prefix}${suf}"
            exit 1
        fi
    done
}

# Tampilkan dua baris pertama [LEWATI]/[ERROR]/[PERINGATAN]/Traceback dari log
# beserta jumlah baris sejenis lainnya.
tampilkan_peringatan() {
    local log=$1
    local baris jumlah
    baris=$(grep -E "^\[(LEWATI|ERROR|PERINGATAN)\]|^Traceback" "$log" || true)
    if [ -z "$baris" ]; then
        return 0
    fi
    jumlah=$(printf "%s\n" "$baris" | wc -l)
    printf "%s\n" "$baris" | head -2 | sed 's/^/      /'
    if [ "$jumlah" -gt 2 ]; then
        echo "      ... dan $((jumlah - 2)) baris sejenis"
    fi
}

# Jalankan parser dengan keluaran ke log. Bila parser gagal, tampilkan
# 20 baris terakhir log dan hentikan skrip dengan kode keluar parser.
jalankan_parser() {
    local nama=$1
    shift
    local log="$FOLDER_KERJA/log-$nama.txt"
    local status
    # -u menjaga urutan stdout dan stderr di log.
    set +e
    python3 -u "$SCRIPT_DIR/$nama" "$@" > "$log" 2>&1
    status=$?
    set -e
    if [ "$status" -ne 0 ]; then
        printf "  %-30s GAGAL (kode %d)\n" "$nama" "$status"
        tampilkan_peringatan "$log"
        echo "  --- 20 baris terakhir keluaran $nama ---"
        tail -20 "$log"
        echo "[GAGAL] $nama keluar dengan kode $status."
        echo "        Ringkasan skenario tidak lengkap; ALL_SUMMARY tidak diperbarui."
        exit "$status"
    fi
    echo "  $nama"
    tampilkan_peringatan "$log"
}

if [ "$#" -ne 4 ]; then
    echo "Cara pakai: $0 <nUav> <speed> <offeredLoad> <label>"
    echo "Contoh    : $0 5 10 16 T13K1"
    exit 1
fi

N_UAV=$1
SPEED=$2
OFFERED_LOAD=$3
LABEL=$4
N_RUNS=50

# Folder penyimpanan hasil, relatif terhadap direktori ns-3 atau path absolut.
FOLDER_HASIL="results"

mkdir -p "$FOLDER_HASIL"

# Folder kerja simulasi sekaligus tempat penanda waktu dan log sementara.
FOLDER_KERJA=$(mktemp -d)
trap 'rm -rf "$FOLDER_KERJA"' EXIT
# Hentikan skrip saat Ctrl-C.
trap 'echo ""; exit 130' INT

TOTAL_SIM=$((N_RUNS * 2))
POLA="${LABEL}-n$(printf %g "$N_UAV")-v$(printf %g "$SPEED")-load$(printf %g "$OFFERED_LOAD")"

echo "$GARIS"
echo " $LABEL"
echo "   Parameter : nUav=$N_UAV  speed=$SPEED m/s  offeredLoad=$OFFERED_LOAD kbps"
echo "   Ulangan   : $N_RUNS run x 2 protokol = $TOTAL_SIM simulasi"
echo "   Folder    : $FOLDER_HASIL/"
echo "$GARIS"

echo ""
echo "SIMULASI"
if [ "${PARSE_ONLY:-0}" = "1" ]; then
    # Log lifetime boleh hanya berisi header jika belum ada episode yang berakhir.
    echo "  Dilewati (PARSE_ONLY=1); memeriksa keluaran yang sudah ada."
    for PROTO_TAG in std etx; do
        for RUN in $(seq 1 $N_RUNS); do
            cek_keluaran "$(prefiks_run "$PROTO_TAG" "$RUN")"
        done
    done
else
    # Simulasi menulis ke results/ di folder kerjanya; hasil tiap run dipindah ke FOLDER_HASIL.
    PENANDA="$FOLDER_KERJA/penanda"
    LOG_RUN="$FOLDER_KERJA/log-run.txt"
    NOMOR=0
    for PROTOCOL in false true; do
        if [ "$PROTOCOL" == "true" ]; then
            PROTO_NAME="AODV-ETX"
            PROTO_TAG="etx"
        else
            PROTO_NAME="AODV konvensional"
            PROTO_TAG="std"
        fi

        for RUN in $(seq 1 $N_RUNS); do
            NOMOR=$((NOMOR + 1))
            printf "  [%${#TOTAL_SIM}d/%d] %-17s run %${#N_RUNS}d/%d" \
                "$NOMOR" "$TOTAL_SIM" "$PROTO_NAME" "$RUN" "$N_RUNS"

            # Gunakan penanda waktu untuk membedakan hasil baru dari berkas lama.
            touch "$PENANDA"
            sleep 1
            set +e
            ./ns3 run --cwd="$FOLDER_KERJA" "scratch/aodv-etx-fanet \
                --nUav=$N_UAV \
                --speed=$SPEED \
                --offeredLoad=$OFFERED_LOAD \
                --useEtx=$PROTOCOL \
                --runNumber=$RUN \
                --scenarioLabel=$LABEL \
                --enableAnim=false" > "$LOG_RUN" 2>&1
            STATUS=$?
            set -e
            if [ "$STATUS" -ne 0 ]; then
                echo " GAGAL (kode $STATUS)"
                tail -20 "$LOG_RUN"
                exit "$STATUS"
            fi
            mv -f "$FOLDER_KERJA"/results/* "$FOLDER_HASIL"/ 2>/dev/null || true
            if ! PESAN=$(cek_keluaran "$(prefiks_run "$PROTO_TAG" "$RUN")" "$PENANDA"); then
                echo " GAGAL"
                echo "$PESAN"
                exit 1
            fi
            echo ""
            grep -E "Peringatan|error|Error|Invalid|FATAL|FAILED" "$LOG_RUN" | sed 's/^/      /' || true
        done
    done
fi

# Daftar XML hasil run tanpa berkas -anim.xml.
XML_FILES=()
for f in "$FOLDER_HASIL"/${POLA}-*-run*.xml; do
    case "$f" in
        *-anim.xml) ;;
        *) XML_FILES+=("$f") ;;
    esac
done
XML_COUNT=${#XML_FILES[@]}
if [ "$XML_COUNT" -ne "$TOTAL_SIM" ]; then
    echo "  [GAGAL] File XML tidak lengkap: dapat $XML_COUNT dari $TOTAL_SIM."
    echo "          Parsing DIBATALKAN agar summary timpang tidak masuk ALL_SUMMARY."
    exit 1
fi
echo "  Pemeriksaan: $XML_COUNT/$TOTAL_SIM XML dan $((TOTAL_SIM * 4)) CSV lengkap di $FOLDER_HASIL/"

echo ""
echo "PENGOLAHAN"

# PDR, end-to-end delay, throughput, dan routing overhead (dari log kontrol).
CONTROL_FILES=$(ls "$FOLDER_HASIL"/${POLA}-*-control.csv)
REQUIRE_ARGS=()
if [ "${REQUIRE_CONTROL:-0}" = "1" ]; then
    REQUIRE_ARGS+=(--require-control)
fi
# Hapus ringkasan lama sebelum parsing agar kegagalan tidak menyisakan hasil usang.
rm -f "$FOLDER_HASIL/${LABEL}-summary-flowmonitor.csv"
# shellcheck disable=SC2086
jalankan_parser parse_flowmonitor.py "${XML_FILES[@]}" \
    --control $CONTROL_FILES \
    "${REQUIRE_ARGS[@]}" \
    --summary "$FOLDER_HASIL/${LABEL}-summary-flowmonitor.csv"

# RERR count dan route lifetime.
RERR_FILES=$(ls "$FOLDER_HASIL"/${POLA}-*-rerr.csv)
LIFETIME_FILES=$(ls "$FOLDER_HASIL"/${POLA}-*-routelifetime.csv)
rm -f "$FOLDER_HASIL/${LABEL}-summary-rerr-lifetime.csv"
# shellcheck disable=SC2086
jalankan_parser parse_rerr_routelifetime.py $RERR_FILES $LIFETIME_FILES \
    --summary "$FOLDER_HASIL/${LABEL}-summary-rerr-lifetime.csv"

# Connectivity ratio.
rm -f "$FOLDER_HASIL/${LABEL}-summary-connectivity.csv"
jalankan_parser hitung_connectivity_ratio.py "$FOLDER_HASIL"/${POLA}-*-positions.csv \
    --summary "$FOLDER_HASIL/${LABEL}-summary-connectivity.csv"

# ALL_SUMMARY.csv (gabungan semua skenario di folder hasil).
jalankan_parser generate_all_summary.py "$FOLDER_HASIL"

echo ""
echo "HASIL $LABEL (rata-rata per run)"
LC_ALL=C awk -F, -v label="$LABEL" '
    function nilai(proto, nama,    f, s) {
        split(baris[proto], f, ",")
        if (f[kol[nama]] == "") return "-"
        s = sprintf("%.2f", f[kol[nama]])
        sub(/\./, ",", s)
        return s
    }
    { sub(/\r$/, "") }
    NR == 1 { for (i = 1; i <= NF; i++) kol[$i] = i; next }
    $1 == label { baris[$2] = $0 }
    END {
        if (!("ETX" in baris) && !("STD" in baris)) {
            print "  Baris " label " tidak ditemukan di ALL_SUMMARY.csv."
            exit
        }
        n = split("PDR (%)|End-to-end delay (ms)|Throughput (kbps)|Routing overhead (%)|RERR count|Route lifetime (ms)|Connectivity ratio (%)", judul, "|")
        split("pdr_percent delay_ms throughput_kbps routing_overhead_percent rerr_count avg_route_lifetime_ms connectivity_ratio_percent", kolom, " ")
        printf "  %-24s %10s %19s\n", "Metrik", "AODV-ETX", "AODV konvensional"
        for (i = 1; i <= n; i++)
            printf "  %-24s %10s %19s\n", judul[i], nilai("ETX", kolom[i]), nilai("STD", kolom[i])
    }' "$FOLDER_HASIL/ALL_SUMMARY.csv"

echo ""
echo "  Ringkasan : $FOLDER_HASIL/${LABEL}-summary-*.csv"
echo "  Gabungan  : $FOLDER_HASIL/ALL_SUMMARY.csv"
echo "$GARIS"
