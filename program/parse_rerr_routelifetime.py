"""Hitung RERR Count dan Route Lifetime dari hasil simulasi ns-3.

Hitung transmisi RERR dari log kontrol. Ukur lifetime dalam milidetik untuk
dua cakupan, yaitu seluruh entri rute dan pasangan sumber–tujuan flow data.
Secara bawaan, hitung kejadian pada fase data. Untuk lifetime, abaikan rute
ke alamat node pencatat.

Contoh dari direktori ns-3:
    python3 program/parse_rerr_routelifetime.py results/T13K1*-rerr.csv \\
        results/T13K1*-routelifetime.csv \\
        --summary results/T13K1-summary-rerr-lifetime.csv
"""

import argparse
import csv
import sys
import statistics
import xml.etree.ElementTree as ET
from pathlib import Path

# Skenario memberi node i alamat 10.1.1.(i+1).
NODE_ADDR_PREFIX = "10.1.1."
# Port aplikasi data OnOff/PacketSink: 9000 + indeks flow.
DATA_PORT_MIN = 9000
DATA_PORT_MAX = 9099


def _own_address(row: dict) -> str:
    try:
        return f"{NODE_ADDR_PREFIX}{int(row.get('node_id', '')) + 1}"
    except (TypeError, ValueError):
        return ""


def _is_self_route(row: dict) -> bool:
    """Periksa apakah tujuan rute adalah alamat node pencatat."""
    return (row.get("destination") or "").strip() == _own_address(row)


def load_flow_pairs(xml_path: Path) -> set:
    """Pasangan (alamat sumber, alamat tujuan) flow data dari XML FlowMonitor."""
    pairs = set()
    if not xml_path.exists():
        return pairs
    root = ET.parse(xml_path).getroot()
    for flow in root.iter("Flow"):
        if "sourceAddress" not in flow.attrib:
            continue
        try:
            dport = int(flow.get("destinationPort", -1))
        except ValueError:
            continue
        if DATA_PORT_MIN <= dport <= DATA_PORT_MAX:
            pairs.add((flow.get("sourceAddress"), flow.get("destinationAddress")))
    return pairs


def _xml_counterpart(csv_path: Path) -> Path:
    """Cari nama XML FlowMonitor dengan awalan run yang sama."""
    return csv_path.with_name(csv_path.name[: -len("-routelifetime.csv")] + ".xml")


def _avg_ms(rows: list):
    if not rows:
        return None
    return sum(float(r["lifetime_duration_s"]) for r in rows) / len(rows) * 1000.0


def _rounded_stdev(values: list, digits: int, single):
    """Bulatkan simpangan baku sampel, atau pakai single jika n <= 1."""
    if len(values) > 1:
        return round(statistics.stdev(values), digits)
    return single


def _blank(value):
    """Ubah None menjadi sel kosong di CSV."""
    return "" if value is None else value


def detect_protocol(file_name: str) -> str:
    """Ambil protokol dari nama berkas."""
    lowered = file_name.lower()
    if "-etx-" in lowered:
        return "ETX"
    if "-std-" in lowered:
        return "STD"
    return "UNKNOWN"


def _in_warmup(row: dict, warmup: float) -> bool:
    # Gunakan waktu kejadian atau akhir episode untuk menentukan fasenya.
    try:
        return float(row.get("timestamp_s", "0") or 0) < warmup
    except ValueError:
        return False


def _row_event_type(row: dict) -> str:
    """Ambil jenis akhir episode. Gunakan unknown jika nilainya kosong."""
    value = (row.get("event_type") or "unknown").strip()
    return value or "unknown"


def _filter_event_types(rows: list, event_types) -> list:
    if not event_types:
        return rows
    allowed = {str(t).strip() for t in event_types if str(t).strip()}
    if not allowed:
        return rows
    return [row for row in rows if _row_event_type(row) in allowed]


def _dedup_lifetime_rows(rows: list, mode: str) -> list:
    """Pilih satu baris per node, tujuan, dan waktu pembuatan rute.

    first mengambil durasi terpendek, last mengambil yang terpanjang.
    none mempertahankan semua baris.
    """
    if mode == "none" or not rows:
        return rows

    grouped = {}
    for row in rows:
        key = (
            row.get("node_id", ""),
            row.get("destination", ""),
            row.get("route_creation_time_s", ""),
        )
        value = float(row["lifetime_duration_s"])
        if key not in grouped:
            grouped[key] = (row, value)
        else:
            _, old_value = grouped[key]
            if (mode == "first" and value < old_value) or (mode == "last" and value > old_value):
                grouped[key] = (row, value)

    # Tampilkan episode sesuai urutan berakhirnya.
    return [
        row
        for row, _ in sorted(
            grouped.values(),
            key=lambda item: (
                float(item[0].get("timestamp_s", "0") or 0),
                item[0].get("node_id", ""),
                item[0].get("destination", ""),
            ),
        )
    ]


def _control_counterpart(csv_path: Path) -> Path:
    """Cari nama log kontrol dengan awalan run yang sama."""
    return csv_path.with_name(csv_path.name[: -len("-rerr.csv")] + "-control.csv")


def count_control_rerr(control_path: Path, warmup: float = 10.0,
                       exclude_warmup: bool = True) -> int:
    """Hitung baris rerr pada log kontrol."""
    count = 0
    with open(control_path, newline="") as f:
        for row in csv.DictReader(f):
            if (row.get("type") or "").strip() != "rerr":
                continue
            if exclude_warmup and _in_warmup(row, warmup):
                continue
            count += 1
    return count


def parse_rerr_file(csv_path: Path, warmup: float = 10.0,
                    exclude_warmup: bool = True) -> dict:
    """Hitung transmisi RERR dari log kontrol, jika tersedia.

    Log *-rerr.csv menjadi cadangan dan hanya mencatat SendRerrMessage().
    RERR dari SendRerrWhenNoRouteToForward() tercatat di log kontrol.
    """
    control_path = _control_counterpart(csv_path)
    if control_path.exists():
        return {
            "file": csv_path.name,
            "protocol": detect_protocol(csv_path.name),
            "metric": "rerr_count",
            "rerr_count": count_control_rerr(control_path, warmup, exclude_warmup),
            "rerr_source": "control_log",
        }
    with open(csv_path, newline="") as f:
        rows = list(csv.DictReader(f))
    if exclude_warmup:
        rows = [r for r in rows if not _in_warmup(r, warmup)]
    return {
        "file": csv_path.name,
        "protocol": detect_protocol(csv_path.name),
        "metric": "rerr_count",
        "rerr_count": len(rows),
        "rerr_source": "rerr_log",
    }


def parse_routelifetime_file(csv_path: Path, warmup: float = 10.0,
                             exclude_warmup: bool = True, dedup: str = "none",
                             event_types=None, merge_next_hop: bool = False,
                             dest_neighbor: str = "all", comm_range: float = 250.0) -> dict:
    """Rata-ratakan durasi episode dalam milidetik.

    Sesuai Tabel 3.17, penggantian next hop menutup satu episode.
    Parameter filter dan penggabungan dipakai untuk analisis sensitivitas.
    """
    with open(csv_path, newline="") as f:
        reader = csv.DictReader(f)
        rows = list(reader)
    if exclude_warmup:
        rows = [r for r in rows if not _in_warmup(r, warmup)]

    n_self = sum(1 for r in rows if _is_self_route(r))
    rows = [r for r in rows if not _is_self_route(r)]
    if dest_neighbor != "all":
        rows = _filter_dest_neighbor(rows, dest_neighbor, csv_path, comm_range)
    if merge_next_hop:
        rows = _merge_next_hop_chains(rows)
    rows = _filter_event_types(rows, event_types)
    rows = _dedup_lifetime_rows(rows, dedup)

    # Tanpa episode yang lolos penyaringan, lifetime tetap tidak terdefinisi.
    avg_lifetime_ms = _avg_ms(rows)

    # Cakupan rute data memakai pasangan sumber–tujuan dari XML FlowMonitor.
    xml_path = _xml_counterpart(csv_path)
    if xml_path.exists():
        pairs = load_flow_pairs(xml_path)
        data_rows = [r for r in rows
                     if (_own_address(r), (r.get("destination") or "").strip()) in pairs]
        avg_lifetime_data_ms = _avg_ms(data_rows)
        n_routes_data = len(data_rows)
    else:
        avg_lifetime_data_ms = None
        n_routes_data = None

    event_type_counts = {}
    for row in rows:
        key = _row_event_type(row)
        event_type_counts[key] = event_type_counts.get(key, 0) + 1

    return {
        "file": csv_path.name,
        "protocol": detect_protocol(csv_path.name),
        "metric": "route_lifetime_ms",
        "n_routes": len(rows),
        "n_self_routes_dropped": n_self,
        "n_routes_data": n_routes_data,
        "avg_route_lifetime_data_ms": (
            avg_lifetime_data_ms  # Simpan nilai sebelum pembulatan.
        ),
        "dedup": dedup,
        "event_type_counts": event_type_counts,
        "avg_route_lifetime_ms": avg_lifetime_ms,
    }


def _merge_next_hop_chains(rows: list) -> list:
    """Sambung episode saat next hop berganti.

    Episode harus memiliki node dan tujuan yang sama. Waktu akhir episode
    lama harus sama dengan waktu mulai episode baru. Hitung durasi rantai
    dari awal hingga rute berakhir. Abaikan rantai yang belum berakhir.
    """
    groups = {}
    for row in rows:
        key = (row.get("node_id", ""), (row.get("destination") or "").strip())
        groups.setdefault(key, {})[row.get("route_creation_time_s", "")] = row
    merged = []
    for episodes in groups.values():
        replaced_at = {r.get("timestamp_s", "") for r in episodes.values()
                       if _row_event_type(r) == "replace_next_hop"}
        for creation, start in episodes.items():
            if creation in replaced_at:
                continue  # Gunakan episode pertama sebagai awal rantai.
            last = start
            visited = {creation}
            # Episode berdurasi nol bisa menunjuk kembali ke dirinya sendiri.
            while (_row_event_type(last) == "replace_next_hop"
                   and last.get("timestamp_s", "") in episodes
                   and last["timestamp_s"] not in visited):
                visited.add(last["timestamp_s"])
                last = episodes[last["timestamp_s"]]
            if _row_event_type(last) == "replace_next_hop":
                continue  # Rantai belum berakhir.
            row = dict(last)
            row["route_creation_time_s"] = start["route_creation_time_s"]
            row["lifetime_duration_s"] = str(
                float(last["timestamp_s"]) - float(start["route_creation_time_s"]))
            merged.append(row)
    merged.sort(key=lambda r: (float(r.get("timestamp_s", "0") or 0),
                               r.get("node_id", ""), r.get("destination", "")))
    return merged


def _positions_counterpart(csv_path: Path) -> Path:
    """Cari nama log posisi dengan awalan run yang sama."""
    return csv_path.with_name(csv_path.name[: -len("-routelifetime.csv")] + "-positions.csv")


def load_positions(positions_path: Path) -> dict:
    """Baca posisi (x, y, z) setiap node per detik."""
    snapshots = {}
    with open(positions_path, newline="") as f:
        for row in csv.DictReader(f):
            second = int(round(float(row["time_s"])))
            snapshots.setdefault(second, {})[int(row["node_id"])] = (
                float(row["x"]), float(row["y"]), float(row["z"]))
    return snapshots


def _position_at(snapshots: dict, node_id: int, t: float):
    """Interpolasikan posisi di antara dua snapshot.

    Kecepatan pada model Gauss-Markov tetap di antara dua pembaruan posisi.
    """
    t0 = int(t // 1)
    p0 = snapshots.get(t0, {}).get(node_id)
    p1 = snapshots.get(t0 + 1, {}).get(node_id)
    if p0 is None or p1 is None:
        return p0 if p0 is not None else p1
    w = t - t0
    return tuple(a + (b - a) * w for a, b in zip(p0, p1))


def _dest_is_neighbor(row: dict, snapshots: dict, comm_range: float) -> bool:
    """Periksa jangkauan tujuan saat rute dibuat."""
    node_id = int(row["node_id"])
    destination = (row.get("destination") or "").strip()
    if not destination.startswith(NODE_ADDR_PREFIX):
        raise ValueError(f"alamat tujuan di luar {NODE_ADDR_PREFIX}0/24: {destination}")
    dest_id = int(destination[len(NODE_ADDR_PREFIX):]) - 1
    t = float(row["route_creation_time_s"])
    here = _position_at(snapshots, node_id, t)
    there = _position_at(snapshots, dest_id, t)
    if here is None or there is None:
        raise ValueError(f"posisi node {node_id}/{dest_id} pada t={t} tidak ada di log posisi")
    distance = sum((a - b) ** 2 for a, b in zip(here, there)) ** 0.5
    return distance <= comm_range


def _filter_dest_neighbor(rows: list, mode: str, csv_path: Path, comm_range: float) -> list:
    """Saring episode untuk analisis sensitivitas.

    hop1 dan multihop memakai jumlah hop saat episode berakhir (Subbab 5.2).
    only dan exclude memakai jarak ke tujuan saat rute dibuat.
    """
    if mode in ("hop1", "multihop"):
        if rows and "hop_count" not in rows[0]:
            raise ValueError(f"{csv_path.name}: kolom hop_count tidak ada (log lama)")
        satu = mode == "hop1"
        return [row for row in rows if (int(row["hop_count"]) == 1) == satu]
    if mode not in ("exclude", "only"):
        raise ValueError(f"mode dest_neighbor tidak dikenal: {mode}")
    positions_path = _positions_counterpart(csv_path)
    if not positions_path.exists():
        raise FileNotFoundError(f"log posisi pendamping tidak ada: {positions_path.name}")
    snapshots = load_positions(positions_path)
    keep_neighbor = mode == "only"
    return [row for row in rows
            if _dest_is_neighbor(row, snapshots, comm_range) == keep_neighbor]


def summarize_protocols(rerr_results: list, lifetime_results: list) -> list:
    """Rata-rata dan simpangan baku RERR Count serta Route Lifetime per protokol."""
    grouped = {}

    for result in rerr_results:
        protocol = result.get("protocol", "UNKNOWN")
        if protocol not in grouped:
            grouped[protocol] = {"protocol": protocol, "rerr_runs": 0, "rerr_sum": 0,
                                 "rerr_values": [], "lifetime_runs": 0,
                                 "lifetime_sum": 0.0, "lifetime_values": [],
                                 "lifetime_data_values": []}
        grouped[protocol]["rerr_runs"] += 1
        grouped[protocol]["rerr_sum"] += result["rerr_count"]
        grouped[protocol]["rerr_values"].append(result["rerr_count"])

    for result in lifetime_results:
        protocol = result.get("protocol", "UNKNOWN")
        if protocol not in grouped:
            grouped[protocol] = {"protocol": protocol, "rerr_runs": 0, "rerr_sum": 0,
                                 "rerr_values": [], "lifetime_runs": 0,
                                 "lifetime_sum": 0.0, "lifetime_values": [],
                                 "lifetime_data_values": []}
        grouped[protocol]["lifetime_runs"] += 1
        if result.get("avg_route_lifetime_data_ms") is not None:
            grouped[protocol]["lifetime_data_values"].append(result["avg_route_lifetime_data_ms"])
        if result["avg_route_lifetime_ms"] is not None:
            grouped[protocol]["lifetime_sum"] += result["avg_route_lifetime_ms"]
            grouped[protocol]["lifetime_values"].append(result["avg_route_lifetime_ms"])

    summary = []
    for protocol in sorted(grouped):
        entry = grouped[protocol]
        avg_rerr = (entry["rerr_sum"] / entry["rerr_runs"]) if entry["rerr_runs"] > 0 else 0.0
        # Rata-rata lifetime hanya memakai run dengan nilai terdefinisi.
        n_lifetime_valid = len(entry["lifetime_values"])
        avg_lifetime = (
            entry["lifetime_sum"] / n_lifetime_valid if n_lifetime_valid > 0 else None
        )
        summary.append(
            {
                "protocol": protocol,
                "file": f"AVG_{protocol}",
                "runs": max(entry["rerr_runs"], entry["lifetime_runs"]),
                "avg_rerr_count": round(avg_rerr, 2),
                "std_rerr_count": _rounded_stdev(entry["rerr_values"], 2, 0.0),
                "avg_route_lifetime_ms": (
                    round(avg_lifetime, 3) if avg_lifetime is not None else None
                ),
                "std_route_lifetime_ms": _rounded_stdev(
                    entry["lifetime_values"], 3,
                    0.0 if entry["lifetime_values"] else None),
                "n_lifetime_valid": n_lifetime_valid,
                "n_lifetime_total": entry["lifetime_runs"],
                "avg_route_lifetime_data_ms": (
                    round(statistics.mean(entry["lifetime_data_values"]), 3)
                    if entry["lifetime_data_values"] else None
                ),
                "std_route_lifetime_data_ms": _rounded_stdev(
                    entry["lifetime_data_values"], 3,
                    0.0 if entry["lifetime_data_values"] else None),
                "n_lifetime_data_valid": len(entry["lifetime_data_values"]),
            }
        )
    return summary


def main():
    parser = argparse.ArgumentParser(description="Parsing metrik RERR Count & Route Lifetime ns-3")
    parser.add_argument(
        "files", nargs="+", help="File *-rerr.csv dan/atau *-routelifetime.csv (boleh campur)"
    )
    parser.add_argument(
        "--warmup",
        type=float,
        default=10.0,
        help="Batas warm-up detik (default 10.0; event di bawah ini diabaikan)",
    )
    parser.add_argument(
        "--include-warmup",
        action="store_true",
        help="Hitung juga event fase warm-up (bukan untuk angka utama)",
    )
    parser.add_argument(
        "--dedup",
        choices=["none", "first", "last"],
        default="none",
        help="Dedup event lifetime per (node,destination,creation): "
             "first=life terpendek, last=life terpanjang (default: none/raw)",
    )
    parser.add_argument(
        "--event-types",
        default="",
        help="Filter event_type, mis. 'invalidate' atau 'invalidate,delete' "
             "(default: semua; berkas tanpa kolom = unknown)",
    )
    parser.add_argument(
        "--merge-next-hop",
        action="store_true",
        help="Analisis sensitivitas: rangkai episode yang disambung penggantian "
             "next-hop menjadi satu rute sampai invalidasi (default: tidak)",
    )
    parser.add_argument(
        "--dest-neighbor",
        choices=["all", "hop1", "multihop", "exclude", "only"],
        default="all",
        help="Analisis sensitivitas populasi episode: hop1/multihop = rute satu hop / "
             "lebih dari satu hop menurut kolom hop_count; only/exclude = tujuan dalam/"
             "luar jangkauan --range saat rute dibuat (jarak, butuh *-positions.csv) "
             "(default: all)",
    )
    parser.add_argument(
        "--range",
        type=float,
        default=250.0,
        help="Jangkauan komunikasi (meter) untuk --dest-neighbor (default 250, Tabel 3.12)",
    )
    parser.add_argument("--summary", help="Simpan ringkasan gabungan ke file CSV")
    args = parser.parse_args()
    warmup = args.warmup
    exclude_warmup = not args.include_warmup
    event_types = {x.strip() for x in args.event_types.split(",") if x.strip()} or None

    rerr_results = []
    lifetime_results = []
    failed_files = []

    for f in args.files:
        path = Path(f)
        if not path.exists():
            print(f"[LEWATI] File tidak ditemukan: {f}", file=sys.stderr)
            continue

        try:
            if path.name.endswith("-rerr.csv"):
                result = parse_rerr_file(path, warmup=warmup, exclude_warmup=exclude_warmup)
                rerr_results.append(result)
                print(f"\n=== {result['file']} ===")
                print(f"  RERR Count : {result['rerr_count']} paket")
            elif path.name.endswith("-routelifetime.csv"):
                result = parse_routelifetime_file(
                    path, warmup=warmup, exclude_warmup=exclude_warmup,
                    dedup=args.dedup, event_types=event_types,
                    merge_next_hop=args.merge_next_hop,
                    dest_neighbor=args.dest_neighbor, comm_range=args.range)
                lifetime_results.append(result)
                print(f"\n=== {result['file']} ===")
                print(f"  Jumlah rute tercatat : {result['n_routes']}"
                      + (" (setelah dedup)" if args.dedup != "none" else ""))
                if result["event_type_counts"]:
                    print(f"  Event types          : {result['event_type_counts']}")
                lifetime = result["avg_route_lifetime_ms"]
                lifetime_text = "N/A" if lifetime is None else f"{lifetime} ms"
                print(f"  Avg Route Lifetime   : {lifetime_text}")
            else:
                print(f"[LEWATI] {f}: nama file tidak dikenali (bukan -rerr.csv atau "
                     f"-routelifetime.csv)", file=sys.stderr)
        except Exception as e:
            print(f"[ERROR] Gagal parsing {f}: {e}", file=sys.stderr)
            failed_files.append(f)

    if failed_files:
        print(f"\n[GAGAL] {len(failed_files)} berkas gagal diproses; ringkasan tidak ditulis.",
              file=sys.stderr)
        sys.exit(1)

    if lifetime_results:
        print("\nJenis akhir episode (gabungan semua berkas):")
        for protocol in sorted({r["protocol"] for r in lifetime_results}):
            total = {}
            for r in lifetime_results:
                if r["protocol"] == protocol:
                    for jenis, jumlah in r["event_type_counts"].items():
                        total[jenis] = total.get(jenis, 0) + jumlah
            n_episode = sum(total.values())
            if n_episode == 0:
                continue
            rincian = ", ".join(f"{jenis} {jumlah} ({jumlah / n_episode * 100:.1f}%)"
                                for jenis, jumlah in sorted(total.items()))
            print(f"  {protocol}: {n_episode} episode; {rincian}")

    if args.summary and (rerr_results or lifetime_results):
        protocol_summary = summarize_protocols(rerr_results, lifetime_results)

        with open(args.summary, "w", newline="") as csvfile:
            writer = csv.DictWriter(
                csvfile,
                fieldnames=["protocol", "file", "runs", "metric", "rerr_count",
                           "std_rerr_count", "rerr_source", "n_routes",
                           "avg_route_lifetime_ms",
                           "std_route_lifetime_ms", "n_lifetime_valid",
                           "n_lifetime_total", "n_routes_data",
                           "avg_route_lifetime_data_ms",
                           "std_route_lifetime_data_ms",
                           "n_lifetime_data_valid", "n_self_routes_dropped"],
            )
            writer.writeheader()

            for result in rerr_results:
                writer.writerow(
                    {
                        "protocol": result["protocol"],
                        "file": result["file"],
                        "runs": 1,
                        "metric": "rerr_count",
                        "rerr_count": result["rerr_count"],
                        "std_rerr_count": "",
                        "rerr_source": result.get("rerr_source", ""),
                        "n_routes": "",
                        "avg_route_lifetime_ms": "",
                        "std_route_lifetime_ms": "",
                        "n_lifetime_valid": "",
                        "n_lifetime_total": "",
                        "n_routes_data": "",
                        "avg_route_lifetime_data_ms": "",
                        "std_route_lifetime_data_ms": "",
                        "n_lifetime_data_valid": "",
                        "n_self_routes_dropped": "",
                    }
                )
            for result in lifetime_results:
                writer.writerow(
                    {
                        "protocol": result["protocol"],
                        "file": result["file"],
                        "runs": 1,
                        "metric": "route_lifetime_ms",
                        "rerr_count": "",
                        "std_rerr_count": "",
                        "rerr_source": "",
                        "n_routes": result["n_routes"],
                        "avg_route_lifetime_ms": _blank(result["avg_route_lifetime_ms"]),
                        "std_route_lifetime_ms": "",
                        "n_lifetime_valid": "",
                        "n_lifetime_total": "",
                        "n_routes_data": _blank(result["n_routes_data"]),
                        "avg_route_lifetime_data_ms": _blank(result["avg_route_lifetime_data_ms"]),
                        "std_route_lifetime_data_ms": "",
                        "n_lifetime_data_valid": "",
                        "n_self_routes_dropped": result["n_self_routes_dropped"],
                    }
                )
            for summary in protocol_summary:
                writer.writerow(
                    {
                        "protocol": summary["protocol"],
                        "file": summary["file"],
                        "runs": summary["runs"],
                        "metric": "AVG",
                        "rerr_count": summary["avg_rerr_count"],
                        "std_rerr_count": summary["std_rerr_count"],
                        "rerr_source": "",
                        "n_routes": "",
                        "avg_route_lifetime_ms": _blank(summary["avg_route_lifetime_ms"]),
                        "std_route_lifetime_ms": _blank(summary["std_route_lifetime_ms"]),
                        "n_lifetime_valid": summary["n_lifetime_valid"],
                        "n_lifetime_total": summary["n_lifetime_total"],
                        "n_routes_data": "",
                        "avg_route_lifetime_data_ms": _blank(summary["avg_route_lifetime_data_ms"]),
                        "std_route_lifetime_data_ms": _blank(summary["std_route_lifetime_data_ms"]),
                        "n_lifetime_data_valid": summary["n_lifetime_data_valid"],
                        "n_self_routes_dropped": "",
                    }
                )

        print("\nRata-rata per protokol:")
        for summary in protocol_summary:
            print(
                f"  {summary['protocol']}: RERR Count {summary['avg_rerr_count']} paket, "
                f"Route Lifetime {summary['avg_route_lifetime_ms']} ms "
                f"(n_valid={summary['n_lifetime_valid']}/n_total={summary['n_lifetime_total']})"
            )
        print(f"\nRingkasan gabungan disimpan ke: {args.summary}")


if __name__ == "__main__":
    main()
