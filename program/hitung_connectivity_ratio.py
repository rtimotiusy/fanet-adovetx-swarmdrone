"""Hitung Connectivity Ratio dari log posisi ns-3.

Pada setiap snapshot, hubungkan node yang berjarak 3D paling jauh 250 m
(jangkauan bawaan). Hitung persentase pasangan node dalam komponen yang sama,
lalu rata-ratakan hasilnya untuk semua snapshot setelah fase pemanasan.

Contoh dari direktori ns-3:
    python3 program/hitung_connectivity_ratio.py results/T13K1*-positions.csv \\
        --summary results/T13K1-summary-connectivity.csv
"""

import argparse
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path


class UnionFind:
    """Kelompokkan node ke dalam komponen terhubung."""

    def __init__(self, n):
        self.parent = list(range(n))

    def find(self, x):
        while self.parent[x] != x:
            self.parent[x] = self.parent[self.parent[x]]
            x = self.parent[x]
        return x

    def union(self, a, b):
        ra, rb = self.find(a), self.find(b)
        if ra != rb:
            self.parent[ra] = rb


def read_positions(csv_path: Path):
    """Baca posisi (x, y, z) setiap node per waktu pengamatan."""
    snapshots = defaultdict(dict)
    with open(csv_path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            t = float(row["time_s"])
            node_id = int(row["node_id"])
            x, y, z = float(row["x"]), float(row["y"]), float(row["z"])
            snapshots[t][node_id] = (x, y, z)
    return snapshots


def distance3d(p1, p2):
    return ((p1[0] - p2[0]) ** 2 + (p1[1] - p2[1]) ** 2 + (p1[2] - p2[2]) ** 2) ** 0.5


def connectivity_ratio_at_snapshot(positions: dict, comm_range: float) -> float:
    """Hitung proporsi pasangan yang terhubung pada satu snapshot."""
    node_ids = sorted(positions.keys())
    n = len(node_ids)
    if n < 2:
        return 1.0  # Snapshot tanpa pasangan dianggap terhubung penuh.

    id_to_idx = {nid: i for i, nid in enumerate(node_ids)}
    uf = UnionFind(n)

    for i in range(n):
        for j in range(i + 1, n):
            ni, nj = node_ids[i], node_ids[j]
            if distance3d(positions[ni], positions[nj]) <= comm_range:
                uf.union(id_to_idx[ni], id_to_idx[nj])

    component_size = defaultdict(int)
    for i in range(n):
        component_size[uf.find(i)] += 1

    total_pairs = n * (n - 1) / 2
    connected_pairs = sum(size * (size - 1) / 2 for size in component_size.values())

    return connected_pairs / total_pairs if total_pairs > 0 else 1.0


def compute_connectivity_ratio(csv_path: Path, comm_range: float,
                               warmup: float = 10.0, exclude_warmup: bool = True) -> dict:
    snapshots = read_positions(csv_path)
    if exclude_warmup:
        snapshots = {t: pos for t, pos in snapshots.items() if t >= warmup}
    if not snapshots:
        return {"file": csv_path.name, "n_snapshots": 0, "connectivity_ratio_percent": 0.0}

    ratios = [connectivity_ratio_at_snapshot(pos, comm_range) for pos in snapshots.values()]
    avg_ratio = sum(ratios) / len(ratios)

    return {
        "file": csv_path.name,
        "n_snapshots": len(ratios),
        "connectivity_ratio_percent": round(avg_ratio * 100.0, 2),
        "min_ratio_percent": round(min(ratios) * 100.0, 2),
        "max_ratio_percent": round(max(ratios) * 100.0, 2),
    }


def extract_scenario_label(filename: str) -> str:
    """Ambil nama run dari berkas log posisi."""
    return re.sub(r"-positions\.csv$", "", filename)


def main():
    parser = argparse.ArgumentParser(description="Hitung Connectivity Ratio dari positions.csv")
    parser.add_argument("files", nargs="+", help="File *-positions.csv (bisa lebih dari satu)")
    parser.add_argument(
        "--range",
        type=float,
        default=250.0,
        help="Jangkauan komunikasi dalam meter (default: 250, sesuai Tabel 3.12)",
    )
    parser.add_argument(
        "--warmup",
        type=float,
        default=10.0,
        help="Batas warm-up detik (default 10.0; snapshot di bawah ini diabaikan)",
    )
    parser.add_argument(
        "--include-warmup",
        action="store_true",
        help="Hitung juga snapshot fase warm-up (bukan untuk angka utama)",
    )
    parser.add_argument("--summary", help="Simpan ringkasan gabungan ke file CSV")
    args = parser.parse_args()

    results = []
    failed_files = []
    for f in args.files:
        path = Path(f)
        if not path.exists():
            print(f"[LEWATI] File tidak ditemukan: {f}", file=sys.stderr)
            continue
        try:
            result = compute_connectivity_ratio(
                path, args.range, warmup=args.warmup,
                exclude_warmup=not args.include_warmup)
            result["scenario"] = extract_scenario_label(path.name)
            results.append(result)
            print(f"\n=== {result['file']} ===")
            print(f"  Jumlah snapshot waktu : {result['n_snapshots']}")
            print(f"  Connectivity Ratio    : {result['connectivity_ratio_percent']} %")
            if "min_ratio_percent" in result:
                print(
                    f"  (min: {result['min_ratio_percent']}% , max: {result['max_ratio_percent']}%)"
                )
        except Exception as e:
            print(f"[ERROR] Gagal memproses {f}: {e}", file=sys.stderr)
            failed_files.append(f)

    if failed_files:
        print(f"\n[GAGAL] {len(failed_files)} berkas gagal diproses; ringkasan tidak ditulis.",
              file=sys.stderr)
        sys.exit(1)

    if args.summary and results:
        # ETX dan STD memakai mobilitas yang sama pada run yang berpasangan.
        avg_ratio = sum(r["connectivity_ratio_percent"] for r in results) / len(results)
        avg_row = {
            "scenario": "AVG_ALL",
            "file": f"AVG dari {len(results)} run",
            "n_snapshots": "",
            "connectivity_ratio_percent": round(avg_ratio, 2),
            "min_ratio_percent": round(min(r["connectivity_ratio_percent"] for r in results), 2),
            "max_ratio_percent": round(max(r["connectivity_ratio_percent"] for r in results), 2),
        }

        with open(args.summary, "w", newline="") as csvfile:
            writer = csv.DictWriter(
                csvfile,
                fieldnames=[
                    "scenario",
                    "file",
                    "n_snapshots",
                    "connectivity_ratio_percent",
                    "min_ratio_percent",
                    "max_ratio_percent",
                ],
            )
            writer.writeheader()
            writer.writerows(results)
            writer.writerow(avg_row)
        print(f"\nRata-rata gabungan ({len(results)} run): "
              f"{avg_row['connectivity_ratio_percent']} %")
        print(f"Ringkasan gabungan disimpan ke: {args.summary}")


if __name__ == "__main__":
    main()
