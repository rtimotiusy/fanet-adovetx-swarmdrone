#!/usr/bin/env python3
"""Gabungkan ringkasan per skenario ke results/ALL_SUMMARY.csv.

Ambil baris AVG_ETX dan AVG_STD dari ringkasan FlowMonitor dan RERR/lifetime.
Gunakan Connectivity Ratio dari AVG_ALL untuk kedua protokol.

Jalankan dari direktori ns-3 dengan python3 program/generate_all_summary.py [folder].
Tanpa argumen, folder yang dibaca adalah results/.
"""

import csv
import os
import re
import glob
import sys


def parse_flowmonitor(filepath):
    """Baca rata-rata FlowMonitor per protokol."""
    result = {}
    if not os.path.exists(filepath):
        return result
    with open(filepath, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row["file"].startswith("AVG_"):
                protocol = row["protocol"]
                result[protocol] = {
                    "pdr_percent": row["avg_pdr_percent"],
                    "pdr_std": row.get("std_pdr_percent", ""),
                    "delay_ms": row["avg_delay_ms"],
                    "delay_std": row.get("std_delay_ms", ""),
                    "throughput_kbps": row["avg_throughput_kbps"],
                    "throughput_std": row.get("std_throughput_kbps", ""),
                    "routing_overhead_percent": row["avg_routing_overhead_percent"],
                    "routing_overhead_std": row.get("std_routing_overhead_percent", ""),
                    "ro_runs": row.get("ro_runs", ""),
                    "n_delay_valid": row.get("delay_runs", ""),
                    "runs": row.get("runs", ""),
                }
    return result


def parse_rerr_lifetime(filepath):
    """Baca rata-rata RERR Count dan Route Lifetime per protokol."""
    result = {}
    if not os.path.exists(filepath):
        return result
    with open(filepath, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row["file"].startswith("AVG_"):
                protocol = row["protocol"]
                result[protocol] = {
                    "rerr_count": row["rerr_count"],
                    "rerr_std": row.get("std_rerr_count", ""),
                    "avg_route_lifetime_ms": row["avg_route_lifetime_ms"],
                    "route_lifetime_std": row.get("std_route_lifetime_ms", ""),
                    "n_lifetime_valid": row.get("n_lifetime_valid", ""),
                    "n_lifetime_total": row.get("n_lifetime_total", ""),
                    "avg_route_lifetime_data_ms": row.get("avg_route_lifetime_data_ms", ""),
                    "route_lifetime_data_std": row.get("std_route_lifetime_data_ms", ""),
                    "n_lifetime_data_valid": row.get("n_lifetime_data_valid", ""),
                    "runs": row.get("runs", ""),
                }
    return result


def parse_connectivity(filepath):
    """Baca Connectivity Ratio gabungan dari baris AVG_ALL."""
    if not os.path.exists(filepath):
        return {}
    with open(filepath, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row["scenario"] == "AVG_ALL":
                return {"connectivity_ratio_percent": row["connectivity_ratio_percent"]}
    return {}


def extract_scenario_name(filename):
    """Ambil label skenario dari bagian nama sebelum -summary-."""
    basename = os.path.basename(filename)
    match = re.match(r"([A-Za-z0-9_-]+)-summary-", basename)
    if match:
        return match.group(1)
    return None


def main():
    script_dir = os.path.dirname(os.path.abspath(__file__))
    if len(sys.argv) > 1:
        base_dir = os.path.abspath(sys.argv[1])
    else:
        base_dir = os.path.join(os.path.dirname(script_dir), "results")

    if not os.path.isdir(base_dir):
        print(f"Folder {base_dir} tidak ditemukan")
        return

    flowmonitor_files = glob.glob(os.path.join(base_dir, "*-summary-flowmonitor.csv"))
    scenarios = sorted(set(
        extract_scenario_name(f) for f in flowmonitor_files
        if extract_scenario_name(f) is not None
    ))

    if not scenarios:
        print(f"Tidak ditemukan file summary-flowmonitor.csv di folder {base_dir}")
        return

    output_path = os.path.join(base_dir, "ALL_SUMMARY.csv")
    fieldnames = [
        "scenario",
        "protocol",
        "pdr_percent",
        "pdr_std",
        "delay_ms",
        "delay_std",
        "n_delay_valid",
        "throughput_kbps",
        "throughput_std",
        "routing_overhead_percent",
        "routing_overhead_std",
        "ro_runs",
        "runs",
        "rerr_count",
        "rerr_std",
        "avg_route_lifetime_ms",
        "route_lifetime_std",
        "n_lifetime_valid",
        "n_lifetime_total",
        "avg_route_lifetime_data_ms",
        "route_lifetime_data_std",
        "n_lifetime_data_valid",
        "connectivity_ratio_percent",
    ]

    with open(output_path, "w", newline="") as csvfile:
        writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
        writer.writeheader()

        for scenario in scenarios:
            fm_path = os.path.join(base_dir, f"{scenario}-summary-flowmonitor.csv")
            rl_path = os.path.join(base_dir, f"{scenario}-summary-rerr-lifetime.csv")
            cr_path = os.path.join(base_dir, f"{scenario}-summary-connectivity.csv")

            fm_data = parse_flowmonitor(fm_path)
            rl_data = parse_rerr_lifetime(rl_path)
            cr_data = parse_connectivity(cr_path)

            for protocol in ["ETX", "STD"]:
                fm = fm_data.get(protocol, {})
                rl = rl_data.get(protocol, {})

                row = {
                    "scenario": scenario,
                    "protocol": protocol,
                    "pdr_percent": fm.get("pdr_percent", ""),
                    "pdr_std": fm.get("pdr_std", ""),
                    "delay_ms": fm.get("delay_ms", ""),
                    "delay_std": fm.get("delay_std", ""),
                    "n_delay_valid": fm.get("n_delay_valid", ""),
                    "throughput_kbps": fm.get("throughput_kbps", ""),
                    "throughput_std": fm.get("throughput_std", ""),
                    "routing_overhead_percent": fm.get("routing_overhead_percent", ""),
                    "routing_overhead_std": fm.get("routing_overhead_std", ""),
                    "ro_runs": fm.get("ro_runs", ""),
                    "runs": fm.get("runs", ""),
                    "rerr_count": rl.get("rerr_count", ""),
                    "rerr_std": rl.get("rerr_std", ""),
                    "avg_route_lifetime_ms": rl.get("avg_route_lifetime_ms", ""),
                    "route_lifetime_std": rl.get("route_lifetime_std", ""),
                    "n_lifetime_valid": rl.get("n_lifetime_valid", ""),
                    "n_lifetime_total": rl.get("n_lifetime_total", ""),
                    "avg_route_lifetime_data_ms": rl.get("avg_route_lifetime_data_ms", ""),
                    "route_lifetime_data_std": rl.get("route_lifetime_data_std", ""),
                    "n_lifetime_data_valid": rl.get("n_lifetime_data_valid", ""),
                    "connectivity_ratio_percent": cr_data.get("connectivity_ratio_percent", ""),
                }
                writer.writerow(row)

    print(f"File ALL_SUMMARY.csv berhasil dibuat: {output_path}")
    print(f"Total skenario: {len(scenarios)}")
    print(f"Total baris data: {len(scenarios) * 2} (ETX + STD per skenario)")


if __name__ == "__main__":
    main()
