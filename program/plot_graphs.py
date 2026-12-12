"""Buat grafik AODV-ETX dan AODV konvensional di results/graphs/.

Grafik batang per skenario dan kelompok memakai ALL_SUMMARY.csv.
Gambar 5.1–5.6 ada di summary_all/summary_<metrik>.png. Gambar 5.7
ada di summary_all/summary_avg_all_metrics.png dan merangkum 13 konfigurasi
unik. Grafik per run memakai CSV per skenario.
"""
import os
from textwrap import fill

import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, MaxNLocator
import numpy as np
import pandas as pd

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
RESULTS_DIR = os.path.join(os.path.dirname(SCRIPT_DIR), "results")
GRAPHS_DIR = os.path.join(RESULTS_DIR, "graphs")

# Kedua label mengulang konfigurasi T13K2. Hitung konfigurasi ini sekali saja.
DUPLICATE_LABELS = ("T14K2", "T15K1")


def format_id(value, decimals=1):
    """Gunakan titik untuk ribuan dan koma untuk desimal."""
    text = f"{value:,.{decimals}f}"
    return text.replace(",", "_").replace(".", ",").replace("_", ".")


def _axis_formatter(value, _pos):
    """Tampilkan label sumbu Y tanpa nol desimal yang tidak perlu."""
    text = format_id(value, 2)
    if "," in text:
        text = text.rstrip("0").rstrip(",")
    return text


def _bar_label(height):
    """Tulis satu desimal untuk nilai di bawah 100 dan bulatkan sisanya."""
    return format_id(height, 1) if height < 100 else format_id(height, 0)


def _annotate_scenario_bars(ax, containers, fontsize):
    """Geser label ke atas jika bertabrakan dengan batang atau label lain."""
    bars = sorted((bar for group in containers for bar in group if bar.get_height() > 0),
                  key=lambda bar: bar.get_height())
    bar_bounds = [bar.get_window_extent() for bar in bars]
    label_bounds = []
    for bar in bars:
        height = bar.get_height()
        center = bar.get_x() + bar.get_width() / 2
        offset = 3
        label = ax.annotate(_bar_label(height), xy=(center, height),
                            xytext=(0, offset), textcoords="offset points",
                            ha="center", va="bottom", fontsize=fontsize)
        bounds = label.get_window_extent().expanded(1.05, 1.08)
        while any(bounds.overlaps(other) for other in bar_bounds + label_bounds):
            offset += fontsize + 2
            label.set_position((0, offset))
            bounds = label.get_window_extent().expanded(1.05, 1.08)
        label_bounds.append(bounds)

    legend = ax.get_legend()
    if any(legend.get_window_extent().overlaps(bounds) for bounds in label_bounds):
        legend_size = legend.prop.get_size_in_points()
        for location in ("upper left", "upper center", "upper right"):
            candidate = ax.legend(loc=location, fontsize=legend_size,
                                  borderaxespad=.25).get_window_extent()
            if not any(candidate.overlaps(bounds) for bounds in bar_bounds + label_bounds):
                return
        ax.legend(fontsize=legend_size)


SCENARIOS = [
    "T13K1", "T13K2", "T13K3", "T13K4",
    "T14K1", "T14K2", "T14K3", "T14K4",
    "T15K1", "T15K2", "T15K3",
    "T16K1", "T16K2", "T16K3", "T16K4",
]

SCENARIO_GROUPS = {
    "T13": ["T13K1", "T13K2", "T13K3", "T13K4"],
    "T14": ["T14K1", "T14K2", "T14K3", "T14K4"],
    "T15": ["T15K1", "T15K2", "T15K3"],
    "T16": ["T16K1", "T16K2", "T16K3", "T16K4"],
}

METRICS_SUMMARY = [
    {"name": "pdr", "label": "Packet Delivery Ratio (%)",
     "col": "pdr_percent"},
    {"name": "delay", "label": "End-to-End Delay (ms)",
     "col": "delay_ms"},
    {"name": "throughput", "label": "Throughput (kbps)",
     "col": "throughput_kbps"},
    {"name": "overhead", "label": "Routing Overhead (%)",
     "col": "routing_overhead_percent"},
    {"name": "rerr", "label": "RERR Count",
     "col": "rerr_count"},
    {"name": "lifetime", "label": "Route Lifetime (ms)",
     "col": "avg_route_lifetime_ms"},
]

COLORS = {"ETX": "#2196F3", "STD": "#FF9800"}
# Gunakan warna lebih gelap untuk panel cetak.
PANEL_COLORS = {"ETX": "#1976D2", "STD": "#EF6C00"}
PANEL_TITLES = {
    "pdr": "(a) PDR (%)",
    "delay": "(b) End-to-End Delay (ms)",
    "throughput": "(c) Throughput (kbps)",
    "overhead": "(d) Routing Overhead (%)",
    "rerr": "(e) RERR Count (paket)",
    "lifetime": "(f) Route Lifetime (ms)",
}

# Setiap entri memuat nama metrik, label sumbu, sumber data, dan kolom.
METRICS_PER_SEED = [
    ("pdr", "Packet Delivery Ratio (%)", "flowmonitor", "avg_pdr_percent"),
    ("delay", "End-to-End Delay (ms)", "flowmonitor", "avg_delay_ms"),
    ("throughput", "Throughput (kbps)", "flowmonitor", "avg_throughput_kbps"),
    ("overhead", "Routing Overhead (%)", "flowmonitor", "avg_routing_overhead_percent"),
    ("rerr", "RERR Count", "rerr", "rerr_count"),
    ("lifetime", "Route Lifetime (ms)", "lifetime", "avg_route_lifetime_ms"),
]


def load_all_summary():
    path = os.path.join(RESULTS_DIR, "ALL_SUMMARY.csv")
    if not os.path.exists(path):
        print(f"ERROR: {path} not found")
        return None
    df = pd.read_csv(path)
    return df


def plot_metric_comparison_all(df, metric, output_dir):
    etx_df = df[df["protocol"] == "ETX"].set_index("scenario")
    std_df = df[df["protocol"] == "STD"].set_index("scenario")
    col = metric["col"]
    etx = etx_df[col]
    std = std_df[col]

    scenarios_present = [s for s in SCENARIOS if s in etx.index and s in std.index]
    if not scenarios_present:
        return None

    x = np.arange(len(scenarios_present))
    width = 0.35

    fig, ax = plt.subplots(figsize=(14, 5))
    bars_etx = ax.bar(x - width / 2, etx[scenarios_present].values, width,
                       label="AODV-ETX", color=COLORS["ETX"], edgecolor="white", linewidth=0.5)
    bars_std = ax.bar(x + width / 2, std[scenarios_present].values, width,
                       label="AODV-STD", color=COLORS["STD"], edgecolor="white", linewidth=0.5)

    ax.set_xlabel("Skenario", fontsize=18)
    ax.set_ylabel(metric["label"], fontsize=18)
    ax.set_title(f"Perbandingan {metric['label']} — ETX vs STD",
                 fontsize=22, fontweight="semibold", pad=9)
    ax.set_xticks(x)
    ax.set_xticklabels(scenarios_present, rotation=45, ha="right", fontsize=17)
    ax.tick_params(axis="y", labelsize=17)
    ax.legend(fontsize=19)
    ax.grid(axis="y", alpha=0.3)
    ax.set_axisbelow(True)
    ax.yaxis.set_major_formatter(FuncFormatter(_axis_formatter))
    ax.margins(y=.40)

    fig.tight_layout()
    _annotate_scenario_bars(ax, (bars_etx, bars_std), fontsize=14)
    fname = os.path.join(output_dir, f"summary_{metric['name']}.png")
    fig.savefig(fname, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return fname


def mean_across_configurations(df):
    """Hitung rata-rata per protokol dengan bobot yang sama untuk tiap konfigurasi."""
    unique = df.loc[~df["scenario"].isin(DUPLICATE_LABELS)]
    run_data = [load_per_seed(scenario) for scenario in unique["scenario"].unique()]
    if run_data and all(data is not None for data in run_data):
        # Ambil nilai per run agar pembulatan ringkasan tidak ikut dirata-ratakan.
        values = [data.groupby(["protocol", "metric"])["value"].mean() for data in run_data]
        return pd.concat(values, axis=1).mean(axis=1).unstack("metric")

    # Pakai ALL_SUMMARY.csv jika ringkasan per run tidak lengkap.
    columns = {metric["col"]: metric["name"] for metric in METRICS_SUMMARY}
    return unique.groupby("protocol")[list(columns)].mean().rename(columns=columns)


def plot_avg_comparison(df, output_dir):
    averages = mean_across_configurations(df).reindex(["ETX", "STD"])
    n = len(METRICS_SUMMARY)
    fig, axes = plt.subplots(1, n, figsize=(3.5 * n, 5), squeeze=False)
    for ax, metric in zip(axes.flat, METRICS_SUMMARY):
        bars = ax.bar(["ETX", "STD"], averages[metric["name"]],
                      color=[COLORS["ETX"], COLORS["STD"]], edgecolor="white", width=0.5)
        ax.set_title(fill(metric["label"], width=16), fontsize=24, fontweight="semibold", pad=8)
        ax.tick_params(axis="x", labelsize=25)
        ax.tick_params(axis="y", labelsize=22)
        ax.grid(axis="y", alpha=0.3)
        ax.set_axisbelow(True)
        ax.yaxis.set_major_locator(MaxNLocator(nbins=4))
        ax.yaxis.set_major_formatter(FuncFormatter(_axis_formatter))
        ax.margins(y=.27)
        for bar in bars:
            h = bar.get_height()
            if pd.notna(h):
                ax.annotate(_bar_label(h), xy=(bar.get_x() + bar.get_width() / 2, h),
                            xytext=(0, 3), textcoords="offset points",
                            ha="center", va="bottom", fontsize=23, fontweight="bold")

    fig.suptitle("Rata-rata Keseluruhan — ETX vs STD",
                 fontsize=33, fontweight="semibold", y=1.01)
    fig.tight_layout(rect=(0, 0, 1, .90), w_pad=1.3)
    fname = os.path.join(output_dir, "summary_avg_all_metrics.png")
    fig.savefig(fname, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return fname


def plot_metric_panel(df, output_dir):
    """Susun enam metrik dalam panel selebar area teks skripsi (14 cm)."""
    etx_df = df[df["protocol"] == "ETX"].set_index("scenario")
    std_df = df[df["protocol"] == "STD"].set_index("scenario")
    present = [s for s in SCENARIOS if s in etx_df.index and s in std_df.index]
    if not present:
        return None
    x = np.arange(len(present))
    width = 0.38

    with plt.rc_context({"font.size": 8, "font.family": "DejaVu Sans"}):
        fig, axes = plt.subplots(3, 2, figsize=(5.5, 7.6))
        for ax, metric in zip(axes.flat, METRICS_SUMMARY):
            col = metric["col"]
            etx_mean = pd.to_numeric(etx_df.loc[present, col], errors="coerce")
            std_mean = pd.to_numeric(std_df.loc[present, col], errors="coerce")
            ax.bar(x - width / 2, etx_mean, width,
                   color=PANEL_COLORS["ETX"], edgecolor="white", linewidth=0.4, label="AODV-ETX")
            ax.bar(x + width / 2, std_mean, width,
                   color=PANEL_COLORS["STD"], edgecolor="white", linewidth=0.4, label="AODV-STD")
            for batas in (3.5, 7.5, 10.5):  # Pisahkan kelompok T13 hingga T16.
                ax.axvline(batas, color="#9e9e9e", linewidth=0.5, linestyle=":")
            ax.set_title(PANEL_TITLES[metric["name"]], fontsize=9.5, loc="left")
            ax.set_xticks(x)
            ax.set_xticklabels(present, rotation=90, fontsize=8.2)
            ax.set_xlim(-0.6, len(present) - 0.4)
            ax.tick_params(axis="y", labelsize=8.5)
            ax.yaxis.set_major_formatter(FuncFormatter(_axis_formatter))
            ax.grid(axis="y", alpha=0.3, linewidth=0.5)
            ax.set_axisbelow(True)
            for side in ("top", "right"):
                ax.spines[side].set_visible(False)

        handles, labels = axes.flat[0].get_legend_handles_labels()
        fig.legend(handles, labels, loc="upper center", ncol=2, frameon=False, fontsize=10.5,
                   bbox_to_anchor=(0.5, 1.0))
        fig.tight_layout(rect=(0, 0, 1, 0.97), h_pad=1.0, w_pad=1.2)
        fname = os.path.join(output_dir, "summary_panel.png")
        fig.savefig(fname, dpi=300)
        plt.close(fig)
    return fname


def plot_scenario_group_summary(df, group_name, scenarios, metric, output_dir):
    etx_df = df[df["protocol"] == "ETX"].set_index("scenario")
    std_df = df[df["protocol"] == "STD"].set_index("scenario")
    col = metric["col"]
    etx = etx_df[col]
    std = std_df[col]

    present = [s for s in scenarios if s in etx.index and s in std.index]
    if not present:
        return None

    x = np.arange(len(present))
    width = 0.35

    fig, ax = plt.subplots(figsize=(10, 5))
    bars_etx = ax.bar(x - width / 2, etx[present].values, width,
                       label="AODV-ETX", color=COLORS["ETX"], edgecolor="white", linewidth=0.5)
    bars_std = ax.bar(x + width / 2, std[present].values, width,
                       label="AODV-STD", color=COLORS["STD"], edgecolor="white", linewidth=0.5)

    ax.set_xlabel("Kombinasi", fontsize=17)
    ax.set_ylabel(metric["label"], fontsize=17)
    ax.set_title(f"{group_name} — {metric['label']} (ETX vs STD)",
                 fontsize=19, fontweight="semibold", pad=9)
    ax.set_xticks(x)
    ax.set_xticklabels(present, fontsize=16)
    ax.tick_params(axis="y", labelsize=15)
    ax.legend(fontsize=17)
    ax.grid(axis="y", alpha=0.3)
    ax.set_axisbelow(True)
    ax.yaxis.set_major_formatter(FuncFormatter(_axis_formatter))
    ax.margins(y=.45)

    fig.tight_layout()
    _annotate_scenario_bars(ax, (bars_etx, bars_std), fontsize=14.5)
    fname = os.path.join(output_dir, f"summary_{group_name}_{metric['name']}.png")
    fig.savefig(fname, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return fname


def run_overall_summary_plots():
    print("=" * 60)
    print("PART 1: Overall Summary Comparison (All Scenarios)")
    print("=" * 60)

    graphs_dir = os.path.join(GRAPHS_DIR, "summary_all")
    os.makedirs(graphs_dir, exist_ok=True)

    df = load_all_summary()
    if df is None:
        return

    print(f"  Loaded {len(df)} rows from ALL_SUMMARY.csv\n")

    for metric in METRICS_SUMMARY:
        out = plot_metric_comparison_all(df, metric, graphs_dir)
        if out:
            print(f"  {out}")

    out = plot_avg_comparison(df, graphs_dir)
    if out:
        print(f"  {out}")

    out = plot_metric_panel(df, graphs_dir)
    if out:
        print(f"  {out}")

    print("  Done.\n")


def run_scenario_group_plots():
    print("=" * 60)
    print("PART 2: Per-Scenario-Group Summary (T13, T14, T15, T16)")
    print("=" * 60)

    graphs_dir = os.path.join(GRAPHS_DIR, "summary_by_scenario")
    os.makedirs(graphs_dir, exist_ok=True)

    df = load_all_summary()
    if df is None:
        return

    print(f"  Loaded {len(df)} rows from ALL_SUMMARY.csv\n")

    for group_name, scenarios in SCENARIO_GROUPS.items():
        print(f"  --- {group_name} ---")
        for metric in METRICS_SUMMARY:
            out = plot_scenario_group_summary(df, group_name, scenarios, metric, graphs_dir)
            if out:
                print(f"    {out}")
            else:
                print(f"    SKIP {metric['name']} (no data)")

    print("  Done.\n")


def load_per_seed(scenario):
    """Baca nilai metrik tiap run untuk satu skenario."""
    fm_path = os.path.join(RESULTS_DIR, f"{scenario}-summary-flowmonitor.csv")
    rl_path = os.path.join(RESULTS_DIR, f"{scenario}-summary-rerr-lifetime.csv")
    if not (os.path.exists(fm_path) and os.path.exists(rl_path)):
        return None
    frames = []
    fm = pd.read_csv(fm_path)
    fm = fm[fm["protocol"].isin(["ETX", "STD"]) & ~fm["file"].str.startswith("AVG")].copy()
    fm["run"] = fm["file"].str.extract(r"-run(\d+)", expand=False).astype(int)
    rl = pd.read_csv(rl_path)
    rl = rl[rl["protocol"].isin(["ETX", "STD"]) & ~rl["file"].str.startswith("AVG")].copy()
    rl["run"] = rl["file"].str.extract(r"-run(\d+)", expand=False).astype(int)
    for name, _label, source, col in METRICS_PER_SEED:
        if source == "flowmonitor":
            part = fm
        elif source == "rerr":
            part = rl[rl["metric"] == "rerr_count"]
        else:
            part = rl[rl["metric"] == "route_lifetime_ms"]
        # Pertahankan nilai kosong sebagai NaN agar grafik menampilkan celah.
        frames.append(part[["protocol", "run"]].assign(
            metric=name, value=pd.to_numeric(part[col], errors="coerce")))
    return pd.concat(frames, ignore_index=True)


def plot_metric_per_seed(scenario, name, label, data, output_dir):
    """Gambar nilai ETX dan STD menurut nomor seed."""
    seeds = sorted(data["run"].unique())

    fig, ax = plt.subplots(figsize=(14, 4.8))
    catatan = []
    for proto, marker, legend in (("ETX", "o", "AODV-ETX"), ("STD", "s", "AODV-STD")):
        d = (data[data["protocol"] == proto].set_index("run")["value"]
             .reindex(seeds))  # Sejajarkan seed kedua protokol meski ada nilai yang kosong.
        ax.plot(seeds, d.values, color=COLORS[proto], marker=marker,
                markersize=4, linewidth=1.3, label=legend)
        kosong = [str(r) for r, v in d.items() if pd.isna(v)]
        if kosong:
            catatan.append(f"{proto}: {', '.join(kosong)}")

    judul = f"{scenario} — {label} per seed"
    if catatan:
        catatan_judul = "Tidak terdefinisi (NaN, tidak digambar) pada seed " + "; ".join(catatan)
        judul += "\n" + fill(catatan_judul, width=84)
    ax.set_title(judul, fontsize=21 if not catatan else 18, pad=9)
    ax.set_xlabel("Seed", fontsize=18)
    ax.set_ylabel(label, fontsize=18)
    ax.set_xticks(seeds)
    ax.set_xticklabels([str(seed) for seed in seeds], fontsize=12.5 if len(seeds) > 30 else 16)
    ax.tick_params(axis="y", labelsize=17)
    ax.set_xlim(seeds[0] - 0.5, seeds[-1] + 0.5)
    ax.set_ylim(bottom=0)
    ax.legend(fontsize=19)
    ax.grid(True, alpha=0.3)
    ax.set_axisbelow(True)
    ax.yaxis.set_major_formatter(FuncFormatter(_axis_formatter))

    plt.tight_layout()
    fname = os.path.join(output_dir, f"{scenario}_{name}.png")
    fig.savefig(fname, dpi=150, bbox_inches="tight")
    plt.close(fig)
    return fname, catatan


def run_per_seed_plots():
    print("=" * 60)
    print("PART 3: Per-Seed Line Plots (per skenario, per metrik)")
    print("=" * 60)

    graphs_dir = os.path.join(GRAPHS_DIR, "per_seed")
    os.makedirs(graphs_dir, exist_ok=True)

    count = 0
    for scenario in SCENARIOS:
        df = load_per_seed(scenario)
        if df is None:
            print(f"  SKIP {scenario} (ringkasan per-run tidak ada)")
            continue
        for name, label, _source, _col in METRICS_PER_SEED:
            data = df[df["metric"] == name]
            out, catatan = plot_metric_per_seed(scenario, name, label, data, graphs_dir)
            count += 1
            info = f"  (NaN {'; '.join(catatan)})" if catatan else ""
            print(f"  {out}{info}")

    print(f"  Done. {count} plots.\n")


def main():
    os.makedirs(GRAPHS_DIR, exist_ok=True)

    run_overall_summary_plots()
    run_scenario_group_plots()
    run_per_seed_plots()

    print("=" * 60)
    print(f"All graphs saved to '{GRAPHS_DIR}/'")
    print("=" * 60)
    print("Subdirectories:")
    print("  summary_all/        - Overall comparison (all scenarios)")
    print("  summary_by_scenario/- Per-group (T13/T14/T15/T16) summaries")
    print("  per_seed/           - Per-scenario line plots per seed")


if __name__ == "__main__":
    main()
