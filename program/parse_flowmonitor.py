"""Hitung PDR, delay, throughput, dan Routing Overhead sesuai Tabel 3.17.

PDR, delay, dan throughput memakai flow data dari XML FlowMonitor.
Routing Overhead memakai log kontrol karena FlowMonitor melewatkan paket
broadcast. Secara bawaan, transmisi pada 10 detik awal dilewati.
Ringkasan memakai sel kosong untuk delay atau overhead yang tak terdefinisi.

Contoh dari direktori ns-3:
    python3 program/parse_flowmonitor.py results/T13K1*.xml \\
        --control results/T13K1*-control.csv \\
        --summary results/T13K1-summary-flowmonitor.csv
"""

import argparse
import csv
import re
import sys
import statistics
import xml.etree.ElementTree as ET
from pathlib import Path

AODV_CONTROL_PORT = 654  # Port UDP paket kontrol AODV.

# *_grace dan *_bad hanya menandai keputusan ETX, jadi tidak ikut dihitung.
DEFAULT_OVERHEAD_TYPES = ("rreq", "rrep", "rerr", "hello", "rrep_ack")


def detect_protocol(file_name: str) -> str:
    lowered = file_name.lower()
    if "-etx-" in lowered:
        return "ETX"
    if "-std-" in lowered:
        return "STD"
    return "UNKNOWN"


def detect_proto_and_run(file_name: str):
    """Ekstrak (protokol, nomor run) dari pola '-etx-run<N>' / '-std-run<N>'."""
    match = re.search(r"-(etx|std)-run(\d+)", file_name.lower())
    if not match:
        return None, None
    return match.group(1).upper(), int(match.group(2))


# Kedua pola mengikuti MakeResultPrefix() dan menerima nama berkas tanpa -load.
XML_RE = re.compile(
    r"^(?P<label>T\d+K\d+(?:-[A-Za-z0-9]+)?)-n(?P<n>\d+)-v(?P<v>[\d.]+)"
    r"(?:-load(?P<load>[\d.]+))?-(?P<proto>etx|std)-run(?P<run>\d+)\.xml$",
    re.IGNORECASE,
)
CTL_RE = re.compile(
    r"^(?P<label>T\d+K\d+(?:-[A-Za-z0-9]+)?)-n(?P<n>\d+)-v(?P<v>[\d.]+)"
    r"(?:-load(?P<load>[\d.]+))?-(?P<proto>etx|std)-run(?P<run>\d+)-control\.csv$",
    re.IGNORECASE,
)


def parse_scen_key(file_name: str):
    """Bentuk kunci (label, n, v, protokol, run) tanpa memakai beban trafik.

    Samakan penulisan kecepatan 10 dan 10.0 agar log tetap dapat dipasangkan.
    """
    base = Path(file_name).name
    for rx in (XML_RE, CTL_RE):
        m = rx.match(base)
        if m:
            try:
                v_norm = str(float(m.group("v")))
            except ValueError:
                v_norm = m.group("v")
            return (
                m.group("label").upper(),
                str(int(m.group("n"))),
                v_norm,
                m.group("proto").upper(),
                int(m.group("run")),
            )
    return None


def scen_group_of_key(key5):
    """Ambil (label, n, v) untuk memeriksa masukan dari satu skenario."""
    return key5[:3] if key5 else None


def load_control_counts(control_paths, warmup=10.0, exclude_warmup=True):
    """Hitung transmisi per tipe dari setiap log kontrol.

    Simpan hasil per skenario, protokol, dan nomor run. Secara bawaan,
    abaikan baris dengan timestamp_s sebelum batas pemanasan.
    """
    table = {}
    for raw in control_paths or []:
        path = Path(raw)
        if not path.exists():
            print(f"[LEWATI] File kontrol tidak ditemukan: {raw}", file=sys.stderr)
            continue
        key5 = parse_scen_key(path.name)
        if key5 is None:
            protocol, run = detect_proto_and_run(path.name)
            if protocol is None:
                print(
                    f"[LEWATI] {path.name}: nama tidak memuat pola '-etx-run<N>'/'-std-run<N>'",
                    file=sys.stderr,
                )
                continue
            print(
                f"[PERINGATAN] {path.name}: nama di luar pola resmi "
                f"<LABEL>-n<N>-v<V>-<proto>-run<R>-control.csv; dipetakan longgar "
                f"sebagai {protocol}-run{run} (rentan tabrakan antar skenario)",
                file=sys.stderr,
            )
            # Pisahkan kunci cadangan dari kunci yang memuat label skenario.
            key5 = ("?", "?", "?", protocol, run)
        counts: dict = {}
        with open(path, newline="") as f:
            for row in csv.DictReader(f):
                if exclude_warmup:
                    try:
                        ts = float(row.get("timestamp_s", "0") or 0)
                    except ValueError:
                        ts = 0.0
                    if ts < warmup:
                        continue
                tipe = (row.get("type") or "").strip()
                if tipe:
                    counts[tipe] = counts.get(tipe, 0) + 1
        if key5 in table:
            print(
                f"[PERINGATAN] duplikat kunci kontrol {key5} dari {path.name}; "
                f"menimpa entri sebelumnya (periksa nama file)",
                file=sys.stderr,
            )
        table[key5] = counts
    return table


def parse_ns_time(value: str) -> float:
    # FlowMonitor menulis waktu dalam nanodetik, misalnya "+2000000000.0ns".
    match = re.match(r"\+?(-?[\d.]+(?:[eE][+-]?\d+)?)ns", value)
    return float(match.group(1)) / 1e9 if match else float(value)


def classify_flows(root) -> dict:
    """Pisahkan flow kontrol dan data berdasarkan port pada Ipv4FlowClassifier."""
    flow_kind = {}
    classifier = root.find("Ipv4FlowClassifier")
    if classifier is None:
        return flow_kind  # XML tanpa classifier: semua flow dianggap data

    for flow in classifier.findall("Flow"):
        flow_id = flow.get("flowId")
        src_port = int(flow.get("sourcePort", -1))
        dst_port = int(flow.get("destinationPort", -1))
        if src_port == AODV_CONTROL_PORT or dst_port == AODV_CONTROL_PORT:
            flow_kind[flow_id] = "control"
        else:
            flow_kind[flow_id] = "data"
    return flow_kind


def summarize_protocols(results: list[dict]) -> list[dict]:
    grouped = {}

    for result in results:
        protocol = result.get("protocol", "UNKNOWN")
        if protocol not in grouped:
            grouped[protocol] = {
                "protocol": protocol,
                "runs": 0,
                "pdr_sum": 0.0,
                "delay_sum": 0.0,
                "delay_runs": 0,
                "throughput_sum": 0.0,
                "ro_sum": 0.0,
                "ro_runs": 0,
                "ctl_sum": 0,
                "ro_sources": set(),
                "pdr_values": [],
                "delay_values": [],
                "throughput_values": [],
                "ro_values": [],
            }

        grouped[protocol]["runs"] += 1
        grouped[protocol]["pdr_sum"] += float(result["pdr_percent"])
        grouped[protocol]["throughput_sum"] += float(result["throughput_kbps"])
        grouped[protocol]["pdr_values"].append(float(result["pdr_percent"]))
        grouped[protocol]["throughput_values"].append(float(result["throughput_kbps"]))
        # Rata-rata delay dan overhead hanya memakai run dengan nilai terdefinisi.
        if result.get("avg_delay_ms") is not None:
            grouped[protocol]["delay_sum"] += float(result["avg_delay_ms"])
            grouped[protocol]["delay_runs"] += 1
            grouped[protocol]["delay_values"].append(float(result["avg_delay_ms"]))
        if result.get("routing_overhead_percent") is not None:
            grouped[protocol]["ro_sum"] += float(result["routing_overhead_percent"])
            grouped[protocol]["ro_runs"] += 1
            grouped[protocol]["ctl_sum"] += int(result.get("control_tx_packets", 0) or 0)
            grouped[protocol]["ro_sources"].add(result.get("ro_source", "?"))
            grouped[protocol]["ro_values"].append(float(result["routing_overhead_percent"]))

    summary = []
    for protocol in sorted(grouped):
        entry = grouped[protocol]
        runs = entry["runs"]
        if runs == 0:
            continue
        ro_runs = entry["ro_runs"]
        summary.append(
            {
                "protocol": protocol,
                "file": f"AVG_{protocol}",
                "runs": runs,
                "avg_pdr_percent": round(entry["pdr_sum"] / runs, 2),
                "std_pdr_percent": (
                    round(statistics.stdev(entry["pdr_values"]), 2)
                    if len(entry["pdr_values"]) > 1 else 0.0
                ),
                "avg_delay_ms": (
                    round(entry["delay_sum"] / entry["delay_runs"], 3)
                    if entry["delay_runs"] > 0 else None
                ),
                "delay_runs": entry["delay_runs"],
                "std_delay_ms": (
                    round(statistics.stdev(entry["delay_values"]), 3)
                    if len(entry["delay_values"]) > 1
                    else (0.0 if entry["delay_values"] else None)
                ),
                "avg_throughput_kbps": round(entry["throughput_sum"] / runs, 2),
                "std_throughput_kbps": (
                    round(statistics.stdev(entry["throughput_values"]), 2)
                    if len(entry["throughput_values"]) > 1 else 0.0
                ),
                "avg_routing_overhead_percent": (
                    round(entry["ro_sum"] / ro_runs, 2) if ro_runs > 0 else None
                ),
                "ro_runs": ro_runs,
                "avg_ctl_total": round(entry["ctl_sum"] / ro_runs, 1) if ro_runs > 0 else "",
                "std_routing_overhead_percent": (
                    round(statistics.stdev(entry["ro_values"]), 2)
                    if len(entry["ro_values"]) > 1 else (0.0 if entry["ro_values"] else None)
                ),
                "ro_source": ",".join(sorted(entry["ro_sources"])) or "",
            }
        )
    return summary


def parse_flowmonitor_file(xml_path: Path,
                           control_counts=None,
                           overhead_types=DEFAULT_OVERHEAD_TYPES) -> dict:
    """Hitung metrik satu run dari XML dan hitungan per tipe di log kontrol.

    control_counts bernilai None jika log kontrol tidak tersedia.
    """
    tree = ET.parse(xml_path)
    root = tree.getroot()

    flow_kind = classify_flows(root)

    total_tx_packets = 0
    total_rx_packets = 0
    total_rx_bytes = 0
    total_delay_sum_sec = 0.0
    delay_sample_count = 0

    for flow in root.iter("Flow"):
        flow_id = flow.get("flowId")
        # Hanya entri statistik flow yang memuat txPackets.
        if flow_id is None or "txPackets" not in flow.attrib:
            continue

        kind = flow_kind.get(flow_id, "data")
        tx_packets = int(flow.get("txPackets", 0))
        rx_packets = int(flow.get("rxPackets", 0))

        if kind == "control":
            continue

        rx_bytes = int(flow.get("rxBytes", 0))
        delay_sum = parse_ns_time(flow.get("delaySum", "+0ns"))

        total_tx_packets += tx_packets
        total_rx_packets += rx_packets
        total_rx_bytes += rx_bytes
        total_delay_sum_sec += delay_sum
        delay_sample_count += rx_packets

    pdr_percent = (total_rx_packets / total_tx_packets * 100.0) if total_tx_packets > 0 else 0.0
    # Delay rata-rata dihitung per paket data yang diterima.
    avg_delay_ms = (
        (total_delay_sum_sec / delay_sample_count * 1000.0) if delay_sample_count > 0 else None
    )

    # Pakai durasi fase data 100 detik, termasuk jika flow berhenti lebih awal.
    throughput_kbps = (total_rx_bytes * 8.0 / 1000.0 / 100.0)

    if control_counts is not None:
        control_by_type = dict(control_counts)
        control_total = sum(control_counts.get(t, 0) for t in overhead_types)
        ro_source = "control_log"
    else:
        control_by_type = {}
        control_total = 0
        ro_source = "MISSING"

    # Routing Overhead = transmisi kontrol / paket data diterima × 100%.
    routing_overhead_percent = (
        (control_total / total_rx_packets * 100.0) if total_rx_packets > 0 else None
    )
    if ro_source == "MISSING":
        # XML tidak cukup untuk menghitung overhead karena paket broadcast terlewat.
        control_total = None
        routing_overhead_percent = None

    return {
        "file": xml_path.name,
        "protocol": detect_protocol(xml_path.name),
        "tx_packets": total_tx_packets,
        "rx_packets": total_rx_packets,
        "pdr_percent": pdr_percent,
        "avg_delay_ms": avg_delay_ms,
        "throughput_kbps": throughput_kbps,
        "control_tx_packets": control_total,
        "control_by_type": control_by_type,
        "ro_source": ro_source,
        "routing_overhead_percent": (
            routing_overhead_percent  # Simpan nilai sebelum pembulatan.
        ),
    }


def main():
    parser = argparse.ArgumentParser(description="Parsing metrik FlowMonitor ns-3")
    parser.add_argument("files", nargs="+", help="File .xml FlowMonitor (bisa lebih dari satu)")
    parser.add_argument(
        "--control",
        nargs="*",
        default=[],
        help="File *-control.csv hasil logging internal modul routing "
        "(sumber jumlah paket kontrol untuk Routing Overhead)",
    )
    parser.add_argument(
        "--warmup",
        type=float,
        default=10.0,
        help="Batas warm-up detik (default 10.0 = warmUpTime skenario; baris kontrol "
        "dengan timestamp_s di bawah ini diabaikan)",
    )
    parser.add_argument(
        "--include-warmup",
        action="store_true",
        help="Hitung juga paket kontrol fase warm-up (bukan untuk angka utama)",
    )
    parser.add_argument("--summary", help="Simpan ringkasan gabungan ke file CSV")
    parser.add_argument(
        "--require-control",
        action="store_true",
        help="Setiap XML harus punya pasangan *-control.csv (LABEL-n-v-proto-run). "
        "Bila ada yang tidak berpasangan, ringkasan tidak ditulis dan skrip keluar "
        "dengan kode 2. Tanpa opsi ini hanya dicetak peringatan, dan Routing "
        "Overhead run tersebut tidak terdefinisi (ro_source=MISSING).",
    )
    parser.add_argument(
        "--allow-mixed-scenarios",
        action="store_true",
        help="Izinkan --summary untuk masukan dari beberapa skenario (rata-ratanya "
        "tercampur antarskenario). Tanpa opsi ini masukan seperti itu ditolak "
        "(kode keluar 2).",
    )
    args = parser.parse_args()

    control_table = load_control_counts(
        args.control, warmup=args.warmup, exclude_warmup=not args.include_warmup
    )

    results = []
    scen_groups = set()
    missing_controls = []
    failed_files = []
    for f in args.files:
        path = Path(f)
        if not path.exists():
            print(f"[LEWATI] File tidak ditemukan: {f}", file=sys.stderr)
            continue
        try:
            key5 = parse_scen_key(path.name)
            if key5 is not None:
                scen_groups.add(scen_group_of_key(key5))
                cc = control_table.get(key5)
                proto_run_str = f"{key5[0]}-n{key5[1]}-v{key5[2]} {key5[3]}-run{key5[4]}"
            else:
                protocol_hint, run_hint = detect_proto_and_run(path.name)
                cc = None
                proto_run_str = (
                    f"{protocol_hint}-run{run_hint}" if protocol_hint else path.name
                )
                print(
                    f"[PERINGATAN] {path.name}: nama di luar pola resmi "
                    f"<LABEL>-n<N>-v<V>[-load<L>]-<proto>-run<R>.xml; guard "
                    f"skenario dilewati untuk file ini",
                    file=sys.stderr,
                )
            if cc is None:
                if args.require_control:
                    missing_controls.append(f"{path.name} (butuh {proto_run_str})")
                else:
                    print(
                        f"[PERINGATAN] {path.name}: tidak ada log kontrol pasangan "
                        f"({proto_run_str}); Routing Overhead tidak terdefinisi",
                        file=sys.stderr,
                    )
            result = parse_flowmonitor_file(path, control_counts=cc)
            results.append(result)
            print(f"\n=== {result['file']} ===")
            print(f"  Tx Packets (data)     : {result['tx_packets']}")
            print(f"  Rx Packets (data)     : {result['rx_packets']}")
            print(f"  PDR                   : {result['pdr_percent']} %")
            delay_str = "N/A" if result["avg_delay_ms"] is None else f"{result['avg_delay_ms']} ms"
            print(f"  Avg E2E Delay         : {delay_str}")
            print(f"  Throughput            : {result['throughput_kbps']} Kbps")
            breakdown = ", ".join(f"{k}={v}" for k, v in sorted(result["control_by_type"].items()))
            ctl = result["control_tx_packets"]
            print(
                f"  Paket Kontrol Routing : {'-' if ctl is None else f'{ctl} paket'} "
                f"[sumber: {result['ro_source']}]"
                + (f" ({breakdown})" if breakdown else "")
            )
            ro = result["routing_overhead_percent"]
            if ro is None and result["ro_source"] == "MISSING":
                print("  Routing Overhead      : N/A (log kontrol tidak ada)")
            elif ro is None:
                print("  Routing Overhead      : N/A (0 paket data diterima - "
                      "kemungkinan network partition)")
            else:
                print(f"  Routing Overhead      : {ro} %")
        except Exception as e:
            print(f"[ERROR] Gagal parsing {f}: {e}", file=sys.stderr)
            failed_files.append(f)

    if failed_files:
        print(f"\n[GAGAL] {len(failed_files)} berkas gagal diproses; ringkasan tidak ditulis.",
              file=sys.stderr)
        sys.exit(1)

    if args.require_control and missing_controls:
        print(
            f"\n[GAGAL] --require-control: {len(missing_controls)} file XML tanpa "
            f"pasangan *-control.csv; ringkasan tidak ditulis:",
            file=sys.stderr,
        )
        for m in missing_controls[:20]:
            print(f"  - {m}", file=sys.stderr)
        sys.exit(2)

    if args.summary and results:
        scen_groups.discard(None)
        if len(scen_groups) > 1 and not args.allow_mixed_scenarios:
            print(
                f"\n[GAGAL] --summary multi-skenario ditolak: ditemukan "
                f"{len(scen_groups)} grup {sorted(scen_groups)}. Jalankan per-label "
                f"(mis. results/T13K1*.xml) seperti program/jalankan_skenario.sh, "
                f"atau tambahkan --allow-mixed-scenarios (rata-rata tercampur "
                f"antarskenario).",
                file=sys.stderr,
            )
            sys.exit(2)
        protocol_summary = summarize_protocols(results)

        with open(args.summary, "w", newline="") as csvfile:
            writer = csv.DictWriter(
                csvfile,
                fieldnames=[
                    "protocol",
                    "file",
                    "runs",
                    "avg_pdr_percent",
                    "std_pdr_percent",
                    "avg_delay_ms",
                    "std_delay_ms",
                    "delay_runs",
                    "avg_throughput_kbps",
                    "std_throughput_kbps",
                    "avg_routing_overhead_percent",
                    "std_routing_overhead_percent",
                    "ro_runs",
                    "ctl_total",
                    "ro_source",
                ],
            )
            writer.writeheader()
            for result in results:
                writer.writerow(
                    {
                        "protocol": result["protocol"],
                        "file": result["file"],
                        "runs": 1,
                        "avg_pdr_percent": result["pdr_percent"],
                        "std_pdr_percent": "",
                        "avg_delay_ms": (
                            "" if result["avg_delay_ms"] is None
                            else result["avg_delay_ms"]
                        ),
                        "std_delay_ms": "",
                        "delay_runs": "",
                        "avg_throughput_kbps": result["throughput_kbps"],
                        "std_throughput_kbps": "",
                        "avg_routing_overhead_percent": (
                            "" if result["routing_overhead_percent"] is None
                            else result["routing_overhead_percent"]
                        ),
                        "std_routing_overhead_percent": "",
                        "ro_runs": "",
                        "ctl_total": (
                            "" if result["control_tx_packets"] is None
                            else result["control_tx_packets"]
                        ),
                        "ro_source": result["ro_source"],
                    }
                )
            for summary in protocol_summary:
                writer.writerow(
                    {
                        "protocol": summary["protocol"],
                        "file": summary["file"],
                        "runs": summary["runs"],
                        "avg_pdr_percent": summary["avg_pdr_percent"],
                        "std_pdr_percent": summary["std_pdr_percent"],
                        "avg_delay_ms": (
                            "" if summary["avg_delay_ms"] is None
                            else summary["avg_delay_ms"]
                        ),
                        "std_delay_ms": (
                            "" if summary["std_delay_ms"] is None
                            else summary["std_delay_ms"]
                        ),
                        "delay_runs": summary["delay_runs"],
                        "avg_throughput_kbps": summary["avg_throughput_kbps"],
                        "std_throughput_kbps": summary["std_throughput_kbps"],
                        "avg_routing_overhead_percent": (
                            "" if summary["avg_routing_overhead_percent"] is None
                            else summary["avg_routing_overhead_percent"]
                        ),
                        "std_routing_overhead_percent": (
                            "" if summary["std_routing_overhead_percent"] is None
                            else summary["std_routing_overhead_percent"]
                        ),
                        "ro_runs": summary["ro_runs"],
                        "ctl_total": summary.get("avg_ctl_total", ""),
                        "ro_source": summary.get("ro_source", ""),
                    }
                )

        print("\nRata-rata per protokol:")
        for summary in protocol_summary:
            ro_avg = summary["avg_routing_overhead_percent"]
            ro_avg_str = "N/A" if ro_avg is None else f"{ro_avg} %"
            print(
                f"  {summary['protocol']}: PDR {summary['avg_pdr_percent']} %, "
                f"Delay {summary['avg_delay_ms']} ms (n_delay={summary['delay_runs']}), "
                f"Throughput {summary['avg_throughput_kbps']} Kbps, "
                f"Routing Overhead {ro_avg_str} "
                f"(n={summary['runs']}, n_RO={summary['ro_runs']})"
            )
        print(f"\nRingkasan gabungan disimpan ke: {args.summary}")


if __name__ == "__main__":
    main()
